#include "camera/camera_client.h"

#ifdef UI_SIM
#include <string.h>
static camera_client_status_t s_status;
bool camera_client_start(const deck_camera_config_t *config)
{
    if (!deck_camera_config_validate(config)) return false;
    s_status = CAMERA_CLIENT_CONNECTING;
    return true;
}
void camera_client_stop(void) { s_status = CAMERA_CLIENT_IDLE; }
camera_client_status_t camera_client_status(void) { return s_status; }
size_t camera_client_copy_frame(uint8_t *destination, size_t capacity, uint32_t *revision,
                                uint16_t *width, uint16_t *height)
{
    (void)destination; (void)capacity;
    if (revision) *revision = 0;
    if (width) *width = 0;
    if (height) *height = 0;
    return 0;
}
#else
#include "esp_http_client.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "libs/tjpgd/tjpgd.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define CAMERA_HTTP_TIMEOUT_MS 5000
static const char *TAG = "camera_client";
static SemaphoreHandle_t s_lock;
static TaskHandle_t s_task;
static volatile bool s_stop;
static volatile camera_client_status_t s_status;
static deck_camera_config_t s_config;
static uint8_t *s_frame;
static size_t s_length;
static uint16_t s_width;
static uint16_t s_height;
static uint32_t s_revision;

typedef struct {
    const uint8_t *input;
    size_t input_size;
    size_t input_pos;
    uint8_t *output;
    size_t output_capacity;
    uint16_t output_width;
    uint16_t output_height;
    uint16_t crop_x;
    uint16_t crop_y;
    uint16_t crop_width;
    uint16_t crop_height;
} camera_jpeg_decode_t;

static uint16_t ceil_ratio(uint32_t numerator, uint16_t denominator)
{
    return (uint16_t)((numerator + denominator - 1u) / denominator);
}

static size_t jpeg_input(JDEC *decoder, uint8_t *buffer, size_t requested)
{
    camera_jpeg_decode_t *ctx = decoder->device;
    size_t remaining = ctx->input_size - ctx->input_pos;
    size_t count = requested < remaining ? requested : remaining;
    if (buffer && count) memcpy(buffer, ctx->input + ctx->input_pos, count);
    ctx->input_pos += count;
    return count;
}

static int jpeg_output(JDEC *decoder, void *bitmap, JRECT *rect)
{
    camera_jpeg_decode_t *ctx = decoder->device;
    uint16_t source_width = rect->right - rect->left + 1u;
    const uint8_t *source = bitmap;
    size_t stride = (size_t)ctx->output_width * 3u;
    uint16_t crop_right = ctx->crop_x + ctx->crop_width - 1u;
    uint16_t crop_bottom = ctx->crop_y + ctx->crop_height - 1u;
    uint16_t left = rect->left > ctx->crop_x ? rect->left : ctx->crop_x;
    uint16_t right = rect->right < crop_right ? rect->right : crop_right;
    uint16_t top = rect->top > ctx->crop_y ? rect->top : ctx->crop_y;
    uint16_t bottom = rect->bottom < crop_bottom ? rect->bottom : crop_bottom;
    uint16_t out_x1, out_x2, out_y1, out_y2;
    if (stride * ctx->output_height > ctx->output_capacity) return 0;
    if (left > right || top > bottom) return 1;
    out_x1 = ceil_ratio((uint32_t)(left - ctx->crop_x) * ctx->output_width,
                        ctx->crop_width);
    out_x2 = ceil_ratio((uint32_t)(right + 1u - ctx->crop_x) * ctx->output_width,
                        ctx->crop_width) - 1u;
    out_y1 = ceil_ratio((uint32_t)(top - ctx->crop_y) * ctx->output_height,
                        ctx->crop_height);
    out_y2 = ceil_ratio((uint32_t)(bottom + 1u - ctx->crop_y) * ctx->output_height,
                        ctx->crop_height) - 1u;
    for (uint16_t y = out_y1; y <= out_y2; y++) {
        uint16_t source_y = ctx->crop_y +
            ((uint32_t)y * ctx->crop_height / ctx->output_height);
        for (uint16_t x = out_x1; x <= out_x2; x++) {
            uint16_t source_x = ctx->crop_x +
                ((uint32_t)x * ctx->crop_width / ctx->output_width);
            size_t source_offset;
            size_t output_offset;
            source_offset = ((size_t)(source_y - rect->top) * source_width +
                             (source_x - rect->left)) * 3u;
            output_offset = (size_t)y * stride + (size_t)x * 3u;
            if (output_offset + 3u > ctx->output_capacity) return 0;
            memcpy(ctx->output + output_offset, source + source_offset, 3u);
        }
    }
    return 1;
}

static bool decode_jpeg(const uint8_t *jpeg, size_t jpeg_size, uint8_t *output,
                        size_t capacity, uint16_t *width, uint16_t *height)
{
    camera_jpeg_decode_t ctx = {
        .input = jpeg, .input_size = jpeg_size, .output = output,
        .output_capacity = capacity,
    };
    JDEC decoder;
    uint8_t *work = malloc(4096);
    JRESULT result;
    if (!work) return false;
    result = jd_prepare(&decoder, jpeg_input, work, 4096, &ctx);
    if (result != JDR_OK) goto done;
    ctx.output_width = CAMERA_RENDER_MAX_WIDTH;
    ctx.output_height = CAMERA_RENDER_MAX_HEIGHT;
    if ((uint32_t)decoder.width * ctx.output_height >
        (uint32_t)decoder.height * ctx.output_width) {
        ctx.crop_height = decoder.height;
        ctx.crop_width = (uint32_t)decoder.height * ctx.output_width /
                         ctx.output_height;
        ctx.crop_x = (decoder.width - ctx.crop_width) / 2u;
        ctx.crop_y = 0;
    } else {
        ctx.crop_width = decoder.width;
        ctx.crop_height = (uint32_t)decoder.width * ctx.output_height /
                          ctx.output_width;
        ctx.crop_x = 0;
        ctx.crop_y = (decoder.height - ctx.crop_height) / 2u;
    }
    if (!ctx.crop_width || !ctx.crop_height) {
        result = JDR_PAR;
        goto done;
    }
    if ((size_t)ctx.output_width * ctx.output_height * 3u > capacity) {
        result = JDR_MEM1;
        goto done;
    }
    /* Decode MCUs normally and map the centered cover crop directly into the
       display-sized RGB frame, avoiding a second LVGL transform. */
    result = jd_decomp(&decoder, jpeg_output, 0);
    if (result == JDR_OK) {
        *width = ctx.output_width;
        *height = ctx.output_height;
    }
done:
    free(work);
    if (result != JDR_OK) {
        ESP_LOGW(TAG, "JPEG cover decode failed: %d", result);
        return false;
    }
    return true;
}

static bool is_multipart_type(const char *value)
{
    static const char mime[] = "multipart/x-mixed-replace";
    if (!value) return false;
    while (*value == ' ' || *value == '\t') value++;
    return strncasecmp(value, mime, sizeof(mime) - 1) == 0;
}

static esp_err_t on_http_event(esp_http_client_event_t *event)
{
    bool *multipart = event->user_data;
    if (event->event_id == HTTP_EVENT_ON_HEADER && event->header_key &&
        event->header_value && !strcasecmp(event->header_key, "Content-Type") &&
        is_multipart_type(event->header_value)) {
        *multipart = true;
    }
    return ESP_OK;
}

static bool interrupted(void) { return s_stop; }

static void receive_stream(void)
{
    char url[DECK_CAMERA_HOST_LEN + DECK_CAMERA_PATH_LEN + 16];
    uint8_t *incoming = heap_caps_malloc(CAMERA_FRAME_MAX_BYTES,
                                         MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    uint8_t *decoded = heap_caps_malloc(CAMERA_RENDER_MAX_BYTES,
                                        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    size_t length = 0;
    bool in_frame = false;
    bool multipart = false;
    uint8_t prev = 0;
    esp_http_client_handle_t client;
    esp_http_client_config_t config = {
        .timeout_ms = CAMERA_HTTP_TIMEOUT_MS,
        .buffer_size = 1024,
        .keep_alive_enable = true,
    };
    esp_err_t err;
    int64_t header_length;
    if (!incoming || !decoded) {
        ESP_LOGE(TAG, "Unable to allocate camera decode buffers");
        heap_caps_free(decoded);
        heap_caps_free(incoming);
        return;
    }
    snprintf(url, sizeof(url), "http://%s:%u%s", s_config.host,
             (unsigned)s_config.port, s_config.path);
    config.url = url;
    config.event_handler = on_http_event;
    config.user_data = &multipart;
    ESP_LOGI(TAG, "Opening %s", url);
    client = esp_http_client_init(&config);
    if (!client) {
        ESP_LOGE(TAG, "HTTP client initialization failed");
        goto done;
    }
    if (s_config.username[0]) {
        esp_http_client_set_username(client, s_config.username);
        esp_http_client_set_password(client, s_config.password);
        esp_http_client_set_authtype(client, HTTP_AUTH_TYPE_BASIC);
    }
    err = esp_http_client_open(client, 0);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Open failed for %s: %s", url, esp_err_to_name(err));
        goto close;
    }
    header_length = esp_http_client_fetch_headers(client);
    if (header_length < 0) {
        ESP_LOGW(TAG, "Header read failed for %s", url);
        goto close;
    }
    if (esp_http_client_get_status_code(client) != 200) {
        ESP_LOGW(TAG, "Camera returned HTTP %d for %s",
                 esp_http_client_get_status_code(client), url);
        goto close;
    }
    if (!multipart) {
        ESP_LOGW(TAG, "Camera response is not multipart MJPEG: %s", url);
        goto close;
    }
    while (!interrupted()) {
        uint8_t chunk[1024];
        int count = esp_http_client_read(client, (char *)chunk, sizeof(chunk));
        int i;
        if (count <= 0) {
            ESP_LOGW(TAG, "Stream read ended for %s (%d)", url, count);
            break;
        }
        for (i = 0; i < count; i++) {
            uint8_t byte = chunk[i];
            if (!in_frame) {
                if (prev == 0xff && byte == 0xd8) {
                    incoming[0] = 0xff; incoming[1] = 0xd8;
                    length = 2; in_frame = true;
                }
            } else if (length < CAMERA_FRAME_MAX_BYTES) {
                incoming[length++] = byte;
                if (prev == 0xff && byte == 0xd9) {
                    uint16_t width, height;
                    if (decode_jpeg(incoming, length, decoded,
                                    CAMERA_RENDER_MAX_BYTES, &width, &height)) {
                        size_t decoded_size = (size_t)width * height * 3u;
                        xSemaphoreTake(s_lock, portMAX_DELAY);
                        memcpy(s_frame, decoded, decoded_size);
                        s_length = decoded_size;
                        s_width = width;
                        s_height = height;
                        s_revision++;
                        s_status = CAMERA_CLIENT_LIVE;
                        xSemaphoreGive(s_lock);
                    }
                    length = 0; in_frame = false;
                }
            } else {
                length = 0; in_frame = false;
            }
            prev = byte;
        }
    }
close:
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
done:
    heap_caps_free(decoded);
    heap_caps_free(incoming);
}

static void worker(void *arg)
{
    (void)arg;
    while (!s_stop) {
        s_status = CAMERA_CLIENT_CONNECTING;
        receive_stream();
        if (s_stop) break;
        s_status = CAMERA_CLIENT_RETRYING;
        for (int i = 0; i < 20 && !s_stop; i++) vTaskDelay(pdMS_TO_TICKS(100));
    }
    s_task = NULL;
    vTaskDelete(NULL);
}

bool camera_client_start(const deck_camera_config_t *config)
{
    if (!deck_camera_config_validate(config)) return false;
    camera_client_stop();
    if (!s_lock) s_lock = xSemaphoreCreateMutex();
    if (!s_lock) return false;
    if (!s_frame) {
        s_frame = heap_caps_malloc(CAMERA_RENDER_MAX_BYTES,
                                   MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
    if (!s_frame) return false;
    s_config = *config;
    s_stop = false;
    s_length = 0;
    s_width = 0;
    s_height = 0;
    s_status = CAMERA_CLIENT_CONNECTING;
    if (xTaskCreate(worker, "camera_http", 6144, NULL, 3, &s_task) != pdPASS) {
        s_status = CAMERA_CLIENT_IDLE;
        return false;
    }
    return true;
}

void camera_client_stop(void)
{
    if (s_task) {
        s_stop = true;
        while (s_task) vTaskDelay(pdMS_TO_TICKS(20));
    }
    s_status = CAMERA_CLIENT_IDLE;
    s_length = 0;
    s_width = 0;
    s_height = 0;
    if (s_frame) {
        heap_caps_free(s_frame);
        s_frame = NULL;
    }
}

camera_client_status_t camera_client_status(void) { return s_status; }

size_t camera_client_copy_frame(uint8_t *destination, size_t capacity, uint32_t *revision,
                                uint16_t *width, uint16_t *height)
{
    size_t size = 0;
    if (!s_lock || !destination) return 0;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (s_length && capacity >= s_length &&
        (!revision || *revision != s_revision)) {
        size = s_length;
        memcpy(destination, s_frame, size);
        if (revision) *revision = s_revision;
        if (width) *width = s_width;
        if (height) *height = s_height;
    }
    xSemaphoreGive(s_lock);
    return size;
}
#endif
