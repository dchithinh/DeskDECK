#include "board/board.h"
#include "board_time_sync.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs_flash.h"

#include <string.h>

#define SCAN_REC_MAX 16

static const char *TAG = "board.wifi";
static SemaphoreHandle_t s_lock;
static board_wifi_ap_t s_aps[BOARD_WIFI_AP_MAX];
static uint8_t s_ap_count;
static bool s_ready;
static bool s_scanning;
static board_wifi_state_t s_wifi_state = BOARD_WIFI_STATE_DISCONNECTED;

static void set_wifi_state(board_wifi_state_t state)
{
    if (s_lock == NULL) {
        s_wifi_state = state;
        return;
    }
    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    s_wifi_state = state;
    (void)xSemaphoreGive(s_lock);
}

static bool is_auth_failure(uint8_t reason)
{
    switch (reason) {
    case WIFI_REASON_AUTH_EXPIRE:
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_MIC_FAILURE:
    case WIFI_REASON_IE_IN_4WAY_DIFFERS:
    case WIFI_REASON_CONNECTION_FAIL:
        return true;
    default:
        return false;
    }
}

static void copy_ssid(char *dst, const char *src, size_t max_len)
{
    size_t i = 0;

    if (dst == NULL || max_len == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    while (i + 1 < max_len && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static bool has_ssid(const board_wifi_ap_t *list, uint8_t count, const char *ssid)
{
    uint8_t i;

    for (i = 0; i < count; i++) {
        if (strncmp(list[i].ssid, ssid, BOARD_WIFI_SSID_LEN) == 0) {
            return true;
        }
    }
    return false;
}

static void store_ap_records(const wifi_ap_record_t *recs, uint16_t rec_count)
{
    board_wifi_ap_t tmp[BOARD_WIFI_AP_MAX];
    uint8_t n = 0;
    uint16_t i;

    for (i = 0; i < rec_count && n < BOARD_WIFI_AP_MAX; i++) {
        const char *ssid = (const char *)recs[i].ssid;
        if (ssid[0] == '\0' || has_ssid(tmp, n, ssid)) {
            continue;
        }
        copy_ssid(tmp[n].ssid, ssid, BOARD_WIFI_SSID_LEN);
        tmp[n].rssi = recs[i].rssi;
        n++;
    }

    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    memcpy(s_aps, tmp, sizeof(tmp));
    s_ap_count = n;
    s_scanning = false;
    (void)xSemaphoreGive(s_lock);
}

static void handle_scan_done(void)
{
    wifi_ap_record_t recs[SCAN_REC_MAX];
    uint16_t num = SCAN_REC_MAX;

    if (esp_wifi_scan_get_ap_records(&num, recs) == ESP_OK) {
        store_ap_records(recs, num);
    } else {
        (void)xSemaphoreTake(s_lock, portMAX_DELAY);
        s_scanning = false;
        (void)xSemaphoreGive(s_lock);
    }
}

static void handle_sta_disconnected(const wifi_event_sta_disconnected_t *dis)
{
    uint8_t r = dis != NULL ? dis->reason : 0;

    ESP_LOGW(TAG, "Wi-Fi disconnected, reason=%u", (unsigned int)r);
    set_wifi_state(is_auth_failure(r) ? BOARD_WIFI_STATE_AUTH_FAIL
                                       : BOARD_WIFI_STATE_FAIL);
    board_time_sync_disconnected();
}

static void on_wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    if (id == WIFI_EVENT_SCAN_DONE) {
        handle_scan_done();
    } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
        handle_sta_disconnected((const wifi_event_sta_disconnected_t *)data);
    }
}

static void on_ip_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)data;
    if (id == IP_EVENT_STA_GOT_IP) {
        ESP_LOGI(TAG, "Wi-Fi got IP address");
        set_wifi_state(BOARD_WIFI_STATE_CONNECTED);
        if (!board_time_sync_start()) {
            ESP_LOGW(TAG, "Network clock sync could not start");
        }
    }
}

static void init_nvs(void)
{
    esp_err_t err = nvs_flash_init();

    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        (void)nvs_flash_erase();
        (void)nvs_flash_init();
    }
}

static void start_async_scan(void)
{
    wifi_scan_config_t cfg = {0};

    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    if (s_scanning) {
        (void)xSemaphoreGive(s_lock);
        return;
    }
    s_scanning = true;
    (void)xSemaphoreGive(s_lock);

    cfg.show_hidden = false;
    cfg.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    cfg.scan_time.active.min = 0;
    cfg.scan_time.active.max = 60;
    if (esp_wifi_scan_start(&cfg, false) != ESP_OK) {
        (void)xSemaphoreTake(s_lock, portMAX_DELAY);
        s_scanning = false;
        (void)xSemaphoreGive(s_lock);
    }
}

bool board_wifi_init(void)
{
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    wifi_config_t saved_cfg = {0};
    esp_err_t err;

    if (s_ready) {
        return true;
    }
    if (s_lock == NULL) {
        s_lock = xSemaphoreCreateMutex();
        if (s_lock == NULL) {
            return false;
        }
    }
    init_nvs();
    (void)esp_netif_init();
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "event loop init failed (%s)", esp_err_to_name(err));
        return false;
    }
    (void)esp_netif_create_default_wifi_sta();
    if (esp_wifi_init(&cfg) != ESP_OK) {
        ESP_LOGW(TAG, "esp_wifi_init failed");
        return false;
    }
    (void)esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &on_wifi_event, NULL);
    (void)esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &on_ip_event, NULL);
    err = esp_wifi_set_storage(WIFI_STORAGE_FLASH);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Wi-Fi credential storage init failed (%s)", esp_err_to_name(err));
        return false;
    }
    if (esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK || esp_wifi_start() != ESP_OK) {
        ESP_LOGW(TAG, "esp_wifi_start failed");
        return false;
    }
    s_ready = true;
    err = esp_wifi_get_config(WIFI_IF_STA, &saved_cfg);
    if (err == ESP_OK && saved_cfg.sta.ssid[0] != '\0') {
        set_wifi_state(BOARD_WIFI_STATE_CONNECTING);
        err = esp_wifi_connect();
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Reconnecting to saved Wi-Fi network");
            return true;
        }
        ESP_LOGW(TAG, "Saved Wi-Fi reconnect failed to start (%s)", esp_err_to_name(err));
        set_wifi_state(BOARD_WIFI_STATE_FAIL);
    } else if (err != ESP_OK) {
        ESP_LOGW(TAG, "Could not read saved Wi-Fi config (%s)", esp_err_to_name(err));
    }
    start_async_scan();
    return true;
}

uint8_t board_wifi_scan(board_wifi_ap_t *out, uint8_t max_ap)
{
    uint8_t n;
    uint8_t i;

    if (out == NULL || max_ap == 0 || !board_wifi_init()) {
        return 0;
    }
    start_async_scan();

    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    n = s_ap_count < max_ap ? s_ap_count : max_ap;
    for (i = 0; i < n; i++) {
        out[i] = s_aps[i];
    }
    (void)xSemaphoreGive(s_lock);
    return n;
}

bool board_wifi_connect(const char *ssid, const char *pass)
{
    wifi_config_t cfg = {0};

    if (ssid == NULL || ssid[0] == '\0' || !board_wifi_init()) {
        set_wifi_state(BOARD_WIFI_STATE_FAIL);
        return false;
    }
    (void)esp_wifi_scan_stop();
    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    s_scanning = false;
    (void)xSemaphoreGive(s_lock);

    copy_ssid((char *)cfg.sta.ssid, ssid, sizeof(cfg.sta.ssid));
    copy_ssid((char *)cfg.sta.password, pass, sizeof(cfg.sta.password));
    cfg.sta.threshold.authmode = (pass != NULL && pass[0] != '\0')
                                     ? WIFI_AUTH_WPA2_PSK
                                     : WIFI_AUTH_OPEN;
    (void)esp_wifi_disconnect();
    set_wifi_state(BOARD_WIFI_STATE_CONNECTING);
    if (esp_wifi_set_config(WIFI_IF_STA, &cfg) != ESP_OK ||
        esp_wifi_connect() != ESP_OK) {
        set_wifi_state(BOARD_WIFI_STATE_FAIL);
        return false;
    }
    return true;
}

board_wifi_state_t board_wifi_status(void)
{
    board_wifi_state_t st;

    if (s_lock == NULL) {
        return s_wifi_state;
    }
    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    st = s_wifi_state;
    (void)xSemaphoreGive(s_lock);
    return st;
}
