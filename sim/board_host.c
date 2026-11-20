#include "board/board.h"

#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

static bool s_disp;
static board_wifi_state_t s_sim_wifi_state = BOARD_WIFI_STATE_CONNECTED;
static uint64_t s_sim_connect_start_ms;
static char s_sim_last_pass[64];
static char s_sim_last_ssid[BOARD_WIFI_SSID_LEN];
static uint32_t s_sim_connect_count;

static uint64_t sim_now_ms(void)
{
#if defined(_WIN32)
    return (uint64_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
}

bool board_init(void)
{
    s_disp = false;
    return true;
}

void board_restart(void)
{
}

bool board_display_start(void)
{
    s_disp = true;
    return true;
}

bool board_display_started(void)
{
    return s_disp;
}

bool board_display_lock(uint32_t timeout_ms)
{
    (void)timeout_ms;
    return true;
}

void board_display_unlock(void)
{
}

void board_backlight_set(uint8_t pct)
{
    (void)pct;
}

bool board_rtc_init(void)
{
    return true;
}

bool board_rtc_get(time_t *out)
{
    if (out == NULL) {
        return false;
    }
    *out = time(NULL);
    return true;
}

bool board_rtc_set(time_t now)
{
    (void)now;
    return false;
}

bool board_wifi_init(void)
{
    return true;
}

uint8_t board_wifi_scan(board_wifi_ap_t *out, uint8_t max_ap)
{
    static const board_wifi_ap_t defaults[] = {
        { "Desk Network", -45, false },
        { "Home 5G", -52, false },
        { "Studio Guest", -68, false },
        { "Cafe Open", -70, true },
    };
    uint8_t n = (uint8_t)(sizeof(defaults) / sizeof(defaults[0]));
    uint8_t i;

    if (out == NULL || max_ap == 0) {
        return 0;
    }
    if (n > max_ap) {
        n = max_ap;
    }
    for (i = 0; i < n; i++) {
        out[i] = defaults[i];
    }
    return n;
}

bool board_wifi_connect(const char *ssid, const char *pass)
{
    if (ssid == NULL || ssid[0] == '\0') {
        s_sim_wifi_state = BOARD_WIFI_STATE_FAIL;
        return false;
    }
    s_sim_connect_start_ms = sim_now_ms();
    s_sim_wifi_state = BOARD_WIFI_STATE_CONNECTING;
    s_sim_connect_count++;
    strncpy(s_sim_last_ssid, ssid, sizeof(s_sim_last_ssid) - 1);
    s_sim_last_ssid[sizeof(s_sim_last_ssid) - 1] = '\0';
    if (pass != NULL) {
        strncpy(s_sim_last_pass, pass, sizeof(s_sim_last_pass) - 1);
        s_sim_last_pass[sizeof(s_sim_last_pass) - 1] = '\0';
    } else {
        s_sim_last_pass[0] = '\0';
    }
    return true;
}

const char *board_wifi_last_pass_for_test(void)
{
    return s_sim_last_pass;
}

const char *board_wifi_last_ssid_for_test(void)
{
    return s_sim_last_ssid;
}

uint32_t board_wifi_connect_count_for_test(void)
{
    return s_sim_connect_count;
}

void board_wifi_disconnect(void)
{
    s_sim_wifi_state = BOARD_WIFI_STATE_DISCONNECTED;
}

static board_wifi_state_t sim_eval_connection(const char *pass)
{
    if (strcmp(pass, "fail") == 0) {
        return BOARD_WIFI_STATE_FAIL;
    }
    if (strcmp(pass, "wrong") == 0 || strlen(pass) < 8) {
        return BOARD_WIFI_STATE_AUTH_FAIL;
    }
    return BOARD_WIFI_STATE_CONNECTED;
}

board_wifi_state_t board_wifi_status(void)
{
    if (s_sim_wifi_state == BOARD_WIFI_STATE_CONNECTING) {
        uint64_t elapsed = sim_now_ms() - s_sim_connect_start_ms;
        if (elapsed >= 1200) {
            s_sim_wifi_state = sim_eval_connection(s_sim_last_pass);
        }
    }
    return s_sim_wifi_state;
}

#include "esp_log.h"
#include <stdio.h>

static const char *TAG_SIM_ST = "STORAGE_HOST";
#define SIM_CFG_PATH "deskdeck_sim.cfg"

bool board_storage_init(void)
{
    ESP_LOGI(TAG_SIM_ST, "Host storage initialized (target='%s')", SIM_CFG_PATH);
    return true;
}

board_storage_type_t board_storage_get_type(void)
{
    return BOARD_STORAGE_HOST;
}

const char *board_storage_get_name(void)
{
    return "Host File (deskdeck_sim.cfg)";
}

bool board_storage_read_file(const char *filename, void *buf, size_t max_len, size_t *out_len)
{
    FILE *f;
    size_t n;

    if (filename == NULL || buf == NULL || max_len == 0) {
        return false;
    }
    f = fopen(filename, "rb");
    if (f == NULL) {
        ESP_LOGD(TAG_SIM_ST, "File '%s' does not exist yet", filename);
        return false;
    }
    n = fread(buf, 1, max_len, f);
    fclose(f);
    if (out_len != NULL) {
        *out_len = n;
    }
    ESP_LOGD(TAG_SIM_ST, "Read %zu bytes from '%s'", n, filename);
    return n > 0;
}

bool board_storage_write_file(const char *filename, const void *buf, size_t len)
{
    FILE *f;
    size_t n;

    if (filename == NULL || buf == NULL || len == 0) {
        return false;
    }
    f = fopen(filename, "wb");
    if (f == NULL) {
        ESP_LOGE(TAG_SIM_ST, "Failed to open '%s' for writing", filename);
        return false;
    }
    n = fwrite(buf, 1, len, f);
    fclose(f);
    if (n != len) {
        ESP_LOGE(TAG_SIM_ST, "Short write (%zu / %zu bytes) to '%s'", n, len, filename);
        return false;
    }
    ESP_LOGD(TAG_SIM_ST, "Wrote %zu bytes to '%s'", n, filename);
    return true;
}

bool board_storage_read(void *buf, size_t len)
{
    size_t actual = 0;
    return board_storage_read_file(SIM_CFG_PATH, buf, len, &actual) && (actual == len);
}

bool board_storage_write(const void *buf, size_t len)
{
    return board_storage_write_file(SIM_CFG_PATH, buf, len);
}
