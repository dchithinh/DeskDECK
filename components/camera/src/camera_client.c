#include "camera/camera_client.h"
#include "camera/camera_stream.h"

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
void camera_client_ptz(camera_ptz_dir_t dir, bool start) { (void)dir; (void)start; }
#else
#include "esp_http_client.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#ifdef UI_SIM
#include "libs/tjpgd/tjpgd.h"
#else
#include "esp_jpeg_dec.h"
#endif
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define CAMERA_HTTP_TIMEOUT_MS 5000
/* Kept modest on purpose: the worker stack is small, so the read buffer is a
   static buffer rather than a large stack array. */
#define CAMERA_READ_CHUNK_BYTES 2048
#ifdef UI_SIM
#define CAMERA_FRAME_ALLOC(n) heap_caps_malloc((n), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#else
/* esp_new_jpeg writes RGB565 with SIMD and needs a 16-byte aligned destination. */
#define CAMERA_FRAME_ALLOC(n) heap_caps_aligned_alloc(16, (n), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#endif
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
static camera_stream_t s_stream;
static uint8_t s_read_chunk[CAMERA_READ_CHUNK_BYTES];

/* --- PTZ / control channel ---------------------------------------------- */
#define CAMERA_CONTROL_TIMEOUT_MS 800
#define CAMERA_CONTROL_QUEUE_LEN 8
typedef struct {
    char url[192];
    char user[DECK_CAMERA_USER_LEN];
    char pass[DECK_CAMERA_PASS_LEN];
    bool auth;
} camera_ctrl_cmd_t;
static QueueHandle_t s_ctrl_queue;
static TaskHandle_t s_ctrl_task;

#ifdef UI_SIM
typedef struct {
    const uint8_t *input;
    size_t input_size;
    size_t input_pos;
    uint8_t *output;
    size_t output_capacity;
    camera_crop_t crop;
    uint16_t x_map[CAMERA_DECODE_OUT_WIDTH];
    uint16_t y_map[CAMERA_DECODE_OUT_HEIGHT];
} camera_jpeg_decode_t;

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
    camera_blit_t blit = {
        .src = bitmap,
        .src_stride = (uint16_t)(source_width * 3u),
        .crop = &ctx->crop,
        .x_map = ctx->x_map,
        .y_map = ctx->y_map,
        .out = ctx->output,
        .out_capacity = ctx->output_capacity,
    };

    return camera_blit_rect(&blit, rect->left, rect->top, rect->right, rect->bottom);
}

static bool decode_jpeg(const uint8_t *jpeg, size_t jpeg_size, uint8_t *output,
                        size_t capacity, uint16_t *width, uint16_t *height)
{
    /* Work buffer is allocated once instead of per frame: it is internal RAM
       and a per-frame malloc/free measurably fragments and slows the loop. */
    static uint8_t s_work[4096];
    static camera_jpeg_decode_t ctx;
    JDEC decoder;
    JRESULT result;

    if (capacity < CAMERA_DECODE_OUT_BYTES) {
        return false;
    }
    memset(&ctx, 0, sizeof(ctx));
    ctx.input = jpeg;
    ctx.input_size = jpeg_size;
    ctx.output = output;
    ctx.output_capacity = capacity;

    result = jd_prepare(&decoder, jpeg_input, s_work, sizeof(s_work), &ctx);
    if (result != JDR_OK) {
        goto done;
    }
    if (!camera_cover_crop(decoder.width, decoder.height, &ctx.crop)) {
        result = JDR_PAR;
        goto done;
    }
    /* Built once per frame so the blit loop needs no division. */
    camera_build_maps(&ctx.crop, ctx.x_map, ctx.y_map);

    /* Decode MCUs and map the centered cover crop straight into the
       display-sized RGB565 frame, avoiding an LVGL transform at draw time. */
    result = jd_decomp(&decoder, jpeg_output, 0);
    if (result == JDR_OK) {
        *width = CAMERA_DECODE_OUT_WIDTH;
        *height = CAMERA_DECODE_OUT_HEIGHT;
    }
done:
    if (result != JDR_OK) {
        ESP_LOGW(TAG, "JPEG cover decode failed: %d", result);
        return false;
    }
    return true;
}

#else /* !UI_SIM: ESP32-S3 fast path using esp_new_jpeg (SIMD, RGB565 direct) */

/* Nearest-neighbour cover-crop of an RGB565 source into the display frame.
   Only used when the camera serves a size other than the decode output. */
static void blit565(const uint16_t *src, uint16_t src_w,
                    const uint16_t *x_map, const uint16_t *y_map,
                    uint16_t *out)
{
    unsigned ox, oy;

    for (oy = 0; oy < CAMERA_DECODE_OUT_HEIGHT; oy++) {
        const uint16_t *row = src + (uint32_t)y_map[oy] * src_w;
        uint16_t *dst = out + (uint32_t)oy * CAMERA_DECODE_OUT_WIDTH;
        for (ox = 0; ox < CAMERA_DECODE_OUT_WIDTH; ox++) {
            dst[ox] = row[x_map[ox]];
        }
    }
}

static bool decode_jpeg(const uint8_t *jpeg, size_t jpeg_size, uint8_t *output,
                        size_t capacity, uint16_t *width, uint16_t *height)
{
    static uint16_t x_map[CAMERA_DECODE_OUT_WIDTH];
    static uint16_t y_map[CAMERA_DECODE_OUT_HEIGHT];
    jpeg_dec_config_t cfg = DEFAULT_JPEG_DEC_CONFIG();
    jpeg_dec_handle_t dec = NULL;
    jpeg_dec_io_t io;
    jpeg_dec_header_info_t info;
    camera_crop_t crop = {0};
    uint16_t *temp = NULL;
    bool ok = false;

    if (capacity < CAMERA_DECODE_OUT_BYTES) {
        return false;
    }
    cfg.output_type = JPEG_PIXEL_FORMAT_RGB565_LE;
    cfg.rotate = JPEG_ROTATE_0D;
    if (jpeg_dec_open(&cfg, &dec) != JPEG_ERR_OK || dec == NULL) {
        return false;
    }
    memset(&io, 0, sizeof(io));
    memset(&info, 0, sizeof(info));
    io.inbuf = (unsigned char *)jpeg;
    io.inbuf_len = (int)jpeg_size;
    if (jpeg_dec_parse_header(dec, &io, &info) != JPEG_ERR_OK) {
        goto done;
    }
    if (info.width == (int)CAMERA_DECODE_OUT_WIDTH &&
        info.height == (int)CAMERA_DECODE_OUT_HEIGHT) {
        /* Fast path: the camera already serves our size (w=320) -> decode
           straight into the display frame, no crop, no colour conversion. */
        io.outbuf = output;
        if (jpeg_dec_process(dec, &io) != JPEG_ERR_OK) {
            goto done;
        }
    } else {
        /* Off-size source: decode the full frame, then nearest cover-crop it
           into the display frame (keeps the behaviour of any camera size). */
        size_t temp_bytes = (size_t)info.width * (size_t)info.height * 2u;

        if (!camera_cover_crop((uint16_t)info.width, (uint16_t)info.height,
                               &crop)) {
            goto done;
        }
        temp = heap_caps_aligned_alloc(16, temp_bytes,
                                       MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (temp == NULL) {
            goto done;
        }
        io.outbuf = (unsigned char *)temp;
        if (jpeg_dec_process(dec, &io) != JPEG_ERR_OK) {
            goto done;
        }
        camera_build_maps(&crop, x_map, y_map);
        blit565(temp, (uint16_t)info.width, x_map, y_map, (uint16_t *)output);
    }
    *width = CAMERA_DECODE_OUT_WIDTH;
    *height = CAMERA_DECODE_OUT_HEIGHT;
    ok = true;
done:
    jpeg_dec_close(dec);
    if (temp != NULL) {
        heap_caps_free(temp);
    }
    if (!ok) {
        ESP_LOGW(TAG, "esp_new_jpeg decode failed");
    }
    return ok;
}

#endif /* UI_SIM */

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
    uint8_t *decoded = CAMERA_FRAME_ALLOC(CAMERA_DECODE_OUT_BYTES);
    size_t length = 0;
    bool in_frame = false;
    bool multipart = false;
    uint8_t prev = 0;
    esp_http_client_handle_t client;
    esp_http_client_config_t config = {
        .timeout_ms = CAMERA_HTTP_TIMEOUT_MS,
        .buffer_size = 4096,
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
        int count = esp_http_client_read(client, (char *)s_read_chunk,
                                         sizeof(s_read_chunk));
        int i;
        if (count <= 0) {
            ESP_LOGW(TAG, "Stream read ended for %s (%d)", url, count);
            break;
        }
        for (i = 0; i < count; i++) {
            uint8_t byte = s_read_chunk[i];
            if (!in_frame) {
                if (prev == 0xff && byte == 0xd8) {
                    incoming[0] = 0xff; incoming[1] = 0xd8;
                    length = 2; in_frame = true;
                }
            } else if (length < CAMERA_FRAME_MAX_BYTES) {
                incoming[length++] = byte;
                if (prev == 0xff && byte == 0xd9) {
                    uint16_t width, height;
                    /* Skip the decode when the panel has not consumed the
                       previous frame: decoding it would be wasted CPU. */
                    if (camera_stream_should_decode(&s_stream) &&
                        decode_jpeg(incoming, length, decoded,
                                    CAMERA_DECODE_OUT_BYTES, &width, &height)) {
                        /* Publish by swapping in the freshly decoded buffer: no
                           full-frame copy while the UI holds the lock. */
                        xSemaphoreTake(s_lock, portMAX_DELAY);
                        {
                            uint8_t *previous = s_frame;

                            s_frame = decoded;
                            decoded = previous;
                        }
                        s_length = CAMERA_DECODE_OUT_BYTES;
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

/* Sends each queued control request as a short HTTP GET. Runs on its own task
   so the UI thread never blocks on the network. */
static void control_worker(void *arg)
{
    camera_ctrl_cmd_t cmd;
    (void)arg;
    for (;;) {
        if (xQueueReceive(s_ctrl_queue, &cmd, portMAX_DELAY) != pdTRUE) continue;
        esp_http_client_config_t config = {
            .url = cmd.url,
            .method = HTTP_METHOD_GET,
            .timeout_ms = CAMERA_CONTROL_TIMEOUT_MS,
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
        if (!client) continue;
        if (cmd.auth) {
            esp_http_client_set_username(client, cmd.user);
            esp_http_client_set_password(client, cmd.pass);
            esp_http_client_set_authtype(client, HTTP_AUTH_TYPE_BASIC);
        }
        esp_err_t err = esp_http_client_perform(client);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "ptz control failed: %s", esp_err_to_name(err));
        }
        esp_http_client_cleanup(client);
    }
}

void camera_client_ptz(camera_ptz_dir_t dir, bool start)
{
    static const char *const names[] = {"up", "down", "left", "right"};
    camera_ctrl_cmd_t cmd;
    if (!s_ctrl_queue || !s_lock) return;
    if (dir > CAMERA_PTZ_RIGHT) return;
    memset(&cmd, 0, sizeof(cmd));
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (start) {
        snprintf(cmd.url, sizeof(cmd.url), "http://%s:%u/ptz?dir=%s&act=start",
                 s_config.host, (unsigned)s_config.port, names[dir]);
    } else {
        snprintf(cmd.url, sizeof(cmd.url), "http://%s:%u/ptz?dir=stop",
                 s_config.host, (unsigned)s_config.port);
    }
    if (s_config.username[0]) {
        cmd.auth = true;
        snprintf(cmd.user, sizeof(cmd.user), "%s", s_config.username);
        snprintf(cmd.pass, sizeof(cmd.pass), "%s", s_config.password);
    }
    xSemaphoreGive(s_lock);
    /* A dropped "stop" would leave the camera panning, so let stop wait briefly
       for queue space; a flood of "start" taps may drop harmlessly. */
    xQueueSend(s_ctrl_queue, &cmd, start ? 0 : pdMS_TO_TICKS(200));
}

bool camera_client_start(const deck_camera_config_t *config)
{
    if (!deck_camera_config_validate(config)) return false;
    camera_client_stop();
    if (!s_lock) s_lock = xSemaphoreCreateMutex();
    if (!s_lock) return false;
    if (!s_frame) {
        s_frame = CAMERA_FRAME_ALLOC(CAMERA_DECODE_OUT_BYTES);
    }
    if (!s_frame) return false;
    s_config = *config;
    s_stop = false;
    s_length = 0;
    s_width = 0;
    s_height = 0;
    camera_stream_init(&s_stream);
    s_status = CAMERA_CLIENT_CONNECTING;
    /* Control channel for PTZ: a tiny task drains a queue of GET requests so the
       UI thread never waits on the network. Created once, kept for app life. */
    if (!s_ctrl_queue) {
        s_ctrl_queue = xQueueCreate(CAMERA_CONTROL_QUEUE_LEN, sizeof(camera_ctrl_cmd_t));
    }
    if (s_ctrl_queue && !s_ctrl_task) {
        if (xTaskCreatePinnedToCore(control_worker, "cam_ctrl", 6144, NULL, 3,
                                    &s_ctrl_task, 0) != pdPASS) {
            s_ctrl_task = NULL;
        }
    }
    /* Pin the decode worker to core 0: the LVGL/display task runs on core 1
       (task_affinity = 1), so JPEG decode now runs in parallel with rendering
       instead of being preempted by it. Priority 3 stays below the display. */
#ifdef UI_SIM
    if (xTaskCreate(worker, "camera_http", 6144, NULL, 3, &s_task) != pdPASS) {
#else
    if (xTaskCreatePinnedToCore(worker, "camera_http", 6144, NULL, 3, &s_task, 0)
        != pdPASS) {
#endif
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
        /* The panel now owns this frame, so the next decode is worth doing. */
        camera_stream_mark_presented(&s_stream);
    }
    xSemaphoreGive(s_lock);
    return size;
}
#endif
