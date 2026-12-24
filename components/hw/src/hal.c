#include "hal/hal.h"
#include "hal_storage_json.h"
#include "esp_log.h"
#include "board/board.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

static uint8_t s_backlight = 80;
static bool s_pushed;

bool hw_init(void)
{
    time_t rtc;

    s_backlight = 80;
    s_pushed = false;
    setenv("TZ", "ICT-7", 1);
    tzset();
    if (board_rtc_init() && board_rtc_get(&rtc)) {
        struct timeval tv = { .tv_sec = rtc, .tv_usec = 0 };
        (void)settimeofday(&tv, NULL);
    }
    (void)board_wifi_init();
    return true;
}

void hw_restart(void)
{
    board_restart();
}

void hw_backlight_set(uint8_t pct)
{
    if (pct > 100) {
        pct = 100;
    }
    if (s_pushed && pct == s_backlight) {
        return;
    }
    s_backlight = pct;
    s_pushed = true;
    board_backlight_set(pct);
}

uint8_t hw_backlight_get(void)
{
    return s_backlight;
}

void hw_audio_beep(void)
{
    (void)board_buzzer_queue(BOARD_BUZZ_TOUCH);
}

void hw_focus_completion_sound(hw_sound_t sound)
{
    if (sound > HW_SOUND_LONG_BREAK_END) return;
    (void)board_buzzer_queue((board_buzzer_pattern_t)sound);
}

bool hw_climate_read(hw_climate_t *out)
{
    if (out == NULL) {
        return false;
    }
    out->available = false;
    out->temperature_c = NAN;
    out->humidity_rh = NAN;
    return false;
}

bool hw_power_read(hw_power_t *out)
{
    if (out == NULL) {
        return false;
    }
    out->available = false;
    out->battery_pct = NAN;
    out->dc_present = true;
    return false;
}

bool hw_clock_get(time_t *out)
{
    time_t now;

    if (out == NULL) {
        return false;
    }
    now = time(NULL);
    if (now > 1609459200) {
        *out = now;
        return true;
    }
    return board_rtc_get(out);
}

bool hw_clock_set(time_t now)
{
    struct timeval tv;

    if (now <= 0) {
        return false;
    }
    tv.tv_sec = now;
    tv.tv_usec = 0;
    (void)settimeofday(&tv, NULL);
    return board_rtc_set(now);
}

bool hw_display_ready(void)
{
    return board_display_started();
}

uint8_t hw_wifi_scan(hw_wifi_ap_t *out, uint8_t max_ap)
{
    board_wifi_ap_t aps[HW_WIFI_AP_MAX];
    uint8_t cap;
    uint8_t n;
    uint8_t i;

    if (out == NULL || max_ap == 0) {
        return 0;
    }
    cap = max_ap < HW_WIFI_AP_MAX ? max_ap : HW_WIFI_AP_MAX;
    n = board_wifi_scan(aps, cap);
    for (i = 0; i < n; i++) {
        memcpy(out[i].ssid, aps[i].ssid, HW_WIFI_SSID_LEN);
        out[i].ssid[HW_WIFI_SSID_LEN - 1] = '\0';
        out[i].rssi = aps[i].rssi;
        out[i].open = aps[i].open;
    }
    return n;
}

bool hw_wifi_connect(const char *ssid, const char *pass)
{
    return board_wifi_connect(ssid, pass);
}

void hw_wifi_disconnect(void)
{
    board_wifi_disconnect();
}

hw_wifi_state_t hw_wifi_status(void)
{
    return (hw_wifi_state_t)board_wifi_status();
}

static uint32_t calc_crc32(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFF;
    size_t i;
    size_t j;

    for (i = 0; i < len; i++) {
        crc ^= data[i];
        for (j = 0; j < 8; j++) {
            crc = (crc >> 1) ^ (0xEDB88320 & (-(int32_t)(crc & 1)));
        }
    }
    return ~crc;
}

static bool validate_settings(const hw_persisted_settings_t *cfg)
{
    uint32_t expected;
    size_t data_len;

    if (cfg == NULL || cfg->magic != HW_STORAGE_MAGIC || cfg->version != HW_STORAGE_VERSION) {
        return false;
    }
    data_len = offsetof(hw_persisted_settings_t, crc32);
    expected = calc_crc32((const uint8_t *)cfg, data_len);
    return expected == cfg->crc32;
}

static const char *TAG_HAL_ST = "HAL_STORAGE";

static bool load_settings_json(hw_persisted_settings_t *out)
{
    char buf[HW_STORAGE_JSON_BUF_MAX];
    size_t actual = 0;

    if (!board_storage_read_file("deskdeck.json", buf, sizeof(buf) - 1, &actual) || actual == 0) {
        return false;
    }
    buf[actual] = '\0';
    if (!hw_settings_from_json(buf, out)) {
        ESP_LOGW(TAG_HAL_ST, "Corrupt JSON in deskdeck.json");
        return false;
    }
    ESP_LOGI(TAG_HAL_ST, "Loaded settings from deskdeck.json (%zu bytes)", actual);
    return true;
}

static bool load_settings_bin(hw_persisted_settings_t *out)
{
    size_t actual = 0;

    if (!board_storage_read_file("deskdeck.cfg", out, sizeof(*out), &actual) || actual != sizeof(*out)) {
        return false;
    }
    if (!validate_settings(out)) {
        ESP_LOGW(TAG_HAL_ST, "Corrupt binary in deskdeck.cfg (CRC mismatch)");
        return false;
    }
    ESP_LOGI(TAG_HAL_ST, "Loaded settings from deskdeck.cfg (%zu bytes)", actual);
    return true;
}

static bool save_settings_json(const hw_persisted_settings_t *in)
{
    char buf[HW_STORAGE_JSON_BUF_MAX];
    size_t n = hw_settings_to_json(in, buf, sizeof(buf));

    if (n == 0) {
        ESP_LOGE(TAG_HAL_ST, "JSON serialization failed");
        return false;
    }
    if (!board_storage_write_file("deskdeck.json", buf, n)) {
        ESP_LOGE(TAG_HAL_ST, "Failed to write deskdeck.json");
        return false;
    }
    ESP_LOGI(TAG_HAL_ST, "Saved settings in JSON format (%zu bytes)", n);
    return true;
}

static bool __attribute__((unused)) save_settings_bin(const hw_persisted_settings_t *in)
{
    hw_persisted_settings_t payload;
    size_t data_len;

    if (in == NULL) {
        return false;
    }
    payload = *in;
    payload.magic = HW_STORAGE_MAGIC;
    payload.version = HW_STORAGE_VERSION;
    data_len = offsetof(hw_persisted_settings_t, crc32);
    payload.crc32 = calc_crc32((const uint8_t *)&payload, data_len);
    if (!board_storage_write_file("deskdeck.cfg", &payload, sizeof(payload))) {
        ESP_LOGE(TAG_HAL_ST, "Failed to write deskdeck.cfg");
        return false;
    }
    ESP_LOGI(TAG_HAL_ST, "Saved settings in BINARY format (%zu bytes)", sizeof(payload));
    return true;
}

bool hw_storage_init(void)
{
    bool ok = board_storage_init();
    ESP_LOGI(TAG_HAL_ST, "Active format: %s (Build flag: DECK_STORAGE_FORMAT_JSON=%d)",
             hw_storage_get_format_name(), DECK_STORAGE_FORMAT_JSON);
    return ok;
}

hw_storage_backend_t hw_storage_get_backend(void)
{
    return (hw_storage_backend_t)board_storage_get_type();
}

const char *hw_storage_get_backend_name(void)
{
    return board_storage_get_name();
}

hw_storage_format_t hw_storage_get_format(void)
{
#if DECK_STORAGE_FORMAT_JSON
    return HW_STORAGE_FORMAT_JSON;
#else
    return HW_STORAGE_FORMAT_BIN;
#endif
}

const char *hw_storage_get_format_name(void)
{
#if DECK_STORAGE_FORMAT_JSON
    return "JSON";
#else
    return "Binary Struct";
#endif
}

bool hw_storage_load_settings(hw_persisted_settings_t *out)
{
    if (out == NULL) {
        return false;
    }
#if DECK_STORAGE_FORMAT_JSON
    if (load_settings_json(out)) {
        return true;
    }
    return load_settings_bin(out);
#else
    if (load_settings_bin(out)) {
        return true;
    }
    return load_settings_json(out);
#endif
}

bool hw_storage_save_settings(const hw_persisted_settings_t *in)
{
    if (in == NULL) {
        return false;
    }
#if DECK_STORAGE_FORMAT_JSON
    return save_settings_json(in);
#else
    return save_settings_bin(in);
#endif
}

const char *hw_storage_get_filename(const char *ext)
{
    if (ext != NULL && strstr(ext, "cfg") != NULL) {
        return "deskdeck.cfg";
    }
    return "deskdeck.json";
}

bool hw_storage_read_raw(const char *filename, void *buf, size_t max_len, size_t *out_len)
{
    return board_storage_read_file(filename, buf, max_len, out_len);
}

bool hw_storage_write_raw(const char *filename, const void *buf, size_t len)
{
    return board_storage_write_file(filename, buf, len);
}
