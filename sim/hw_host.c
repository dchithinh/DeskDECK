#include "hal/hal.h"
#include "hal_storage_json.h"
#include "board/board.h"
#include "esp_log.h"
#include <stddef.h>
#include <string.h>

static uint8_t s_backlight = 80;
static int s_sound_counts[3];
static int s_beep_count;
static unsigned s_restart_count;

bool hw_init(void)
{
    s_backlight = 80;
    s_restart_count = 0;
    return true;
}

void hw_restart(void)
{
    s_restart_count++;
    board_restart();
}

int sim_restart_count(void)
{
    return (int)s_restart_count;
}

void hw_backlight_set(uint8_t pct)
{
    if (pct > 100) {
        pct = 100;
    }
    s_backlight = pct;
    board_backlight_set(pct);
}

uint8_t hw_backlight_get(void)
{
    return s_backlight;
}

void hw_audio_beep(void)
{
    s_beep_count++;
}

int sim_beep_count(void)
{
    return s_beep_count;
}

void hw_focus_completion_sound(hw_sound_t sound)
{
    if (sound <= HW_SOUND_LONG_BREAK_END) s_sound_counts[sound]++;
}

int sim_sound_count(hw_sound_t sound)
{
    return sound <= HW_SOUND_LONG_BREAK_END ? s_sound_counts[sound] : 0;
}

bool hw_climate_read(hw_climate_t *out)
{
    if (out == NULL) {
        return false;
    }
    out->available = false;
    out->temperature_c = 0;
    out->humidity_rh = 0;
    return false;
}

bool hw_power_read(hw_power_t *out)
{
    if (out == NULL) {
        return false;
    }
    out->available = false;
    out->battery_pct = 0;
    out->dc_present = true;
    return false;
}

bool hw_clock_get(time_t *out)
{
    if (out == NULL) {
        return false;
    }
    *out = time(NULL);
    return true;
}

bool hw_clock_set(time_t now)
{
    (void)now;
    return false;
}

bool hw_display_ready(void)
{
    return board_display_started();
}

uint8_t hw_wifi_scan(hw_wifi_ap_t *out, uint8_t max_ap)
{
    static const hw_wifi_ap_t defaults[] = {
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

static uint32_t sim_calc_crc32(const uint8_t *data, size_t len)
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

static bool sim_validate_settings(const hw_persisted_settings_t *cfg)
{
    uint32_t expected;
    size_t data_len;

    if (cfg == NULL || cfg->magic != HW_STORAGE_MAGIC || cfg->version != HW_STORAGE_VERSION) {
        return false;
    }
    data_len = offsetof(hw_persisted_settings_t, crc32);
    expected = sim_calc_crc32((const uint8_t *)cfg, data_len);
    return expected == cfg->crc32;
}

static const char *TAG_SIM_HAL_ST = "HAL_STORAGE_SIM";

static bool sim_load_settings_json(hw_persisted_settings_t *out)
{
    char buf[HW_STORAGE_JSON_BUF_MAX];
    size_t actual = 0;

    if (!board_storage_read_file("deskdeck_sim.json", buf, sizeof(buf) - 1, &actual) || actual == 0) {
        return false;
    }
    buf[actual] = '\0';
    if (!hw_settings_from_json(buf, out)) {
        ESP_LOGW(TAG_SIM_HAL_ST, "Corrupt JSON in deskdeck_sim.json");
        return false;
    }
    ESP_LOGI(TAG_SIM_HAL_ST, "Loaded settings from deskdeck_sim.json (%zu bytes)", actual);
    return true;
}

static bool sim_load_settings_bin(hw_persisted_settings_t *out)
{
    size_t actual = 0;

    if (!board_storage_read_file("deskdeck_sim.cfg", out, sizeof(*out), &actual) || actual != sizeof(*out)) {
        return false;
    }
    if (!sim_validate_settings(out)) {
        ESP_LOGW(TAG_SIM_HAL_ST, "Corrupt binary in deskdeck_sim.cfg (CRC mismatch)");
        return false;
    }
    ESP_LOGI(TAG_SIM_HAL_ST, "Loaded settings from deskdeck_sim.cfg (%zu bytes)", actual);
    return true;
}

static bool sim_save_settings_json(const hw_persisted_settings_t *in)
{
    char buf[HW_STORAGE_JSON_BUF_MAX];
    size_t n = hw_settings_to_json(in, buf, sizeof(buf));

    if (n == 0) {
        ESP_LOGE(TAG_SIM_HAL_ST, "JSON serialization failed");
        return false;
    }
    if (!board_storage_write_file("deskdeck_sim.json", buf, n)) {
        ESP_LOGE(TAG_SIM_HAL_ST, "Failed to write deskdeck_sim.json");
        return false;
    }
    ESP_LOGI(TAG_SIM_HAL_ST, "Saved settings in JSON format (%zu bytes)", n);
    return true;
}

static bool sim_save_settings_bin(const hw_persisted_settings_t *in)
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
    payload.crc32 = sim_calc_crc32((const uint8_t *)&payload, data_len);
    if (!board_storage_write_file("deskdeck_sim.cfg", &payload, sizeof(payload))) {
        ESP_LOGE(TAG_SIM_HAL_ST, "Failed to write deskdeck_sim.cfg");
        return false;
    }
    ESP_LOGI(TAG_SIM_HAL_ST, "Saved settings in BINARY format (%zu bytes)", sizeof(payload));
    return true;
}

bool hw_storage_init(void)
{
    bool ok = board_storage_init();
    ESP_LOGI(TAG_SIM_HAL_ST, "Active format: %s (Build flag: DECK_STORAGE_FORMAT_JSON=%d)",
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
    if (sim_load_settings_json(out)) {
        return true;
    }
    return sim_load_settings_bin(out);
#else
    if (sim_load_settings_bin(out)) {
        return true;
    }
    return sim_load_settings_json(out);
#endif
}

bool hw_storage_save_settings(const hw_persisted_settings_t *in)
{
    if (in == NULL) {
        return false;
    }
#if DECK_STORAGE_FORMAT_JSON
    return sim_save_settings_json(in);
#else
    return sim_save_settings_bin(in);
#endif
}

const char *hw_storage_get_filename(const char *ext)
{
    if (ext != NULL && strstr(ext, "cfg") != NULL) {
        return "deskdeck_sim.cfg";
    }
    return "deskdeck_sim.json";
}

bool hw_storage_read_raw(const char *filename, void *buf, size_t max_len, size_t *out_len)
{
    return board_storage_read_file(filename, buf, max_len, out_len);
}

bool hw_storage_write_raw(const char *filename, const void *buf, size_t len)
{
    return board_storage_write_file(filename, buf, len);
}
