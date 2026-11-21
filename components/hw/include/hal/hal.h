#ifndef HAL_HAL_H
#define HAL_HAL_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HW_WIFI_SSID_LEN 32
#define HW_WIFI_AP_MAX 6
#define HW_WIFI_SAVED_MAX 4
#define HW_WIFI_PASS_LEN 64

typedef struct {
    char ssid[HW_WIFI_SSID_LEN];
    char pass[HW_WIFI_PASS_LEN];
} hw_wifi_login_t;

typedef struct {
    char ssid[HW_WIFI_SSID_LEN];
    int8_t rssi;
    bool open;
} hw_wifi_ap_t;

typedef enum {
    HW_WIFI_STATE_DISCONNECTED = 0,
    HW_WIFI_STATE_CONNECTING,
    HW_WIFI_STATE_CONNECTED,
    HW_WIFI_STATE_AUTH_FAIL,
    HW_WIFI_STATE_FAIL,
} hw_wifi_state_t;

typedef struct {
    bool available;
    float temperature_c;
    float humidity_rh;
} hw_climate_t;

typedef struct {
    bool available;
    float battery_pct;
    bool dc_present;
} hw_power_t;

bool hw_init(void);
void hw_restart(void);
void hw_backlight_set(uint8_t pct);
uint8_t hw_backlight_get(void);
void hw_audio_beep(void);
typedef enum {
    HW_SOUND_WORK_END = 0,
    HW_SOUND_SHORT_BREAK_END,
    HW_SOUND_LONG_BREAK_END,
} hw_sound_t;
void hw_focus_completion_sound(hw_sound_t sound);
bool hw_climate_read(hw_climate_t *out);
bool hw_power_read(hw_power_t *out);
bool hw_clock_get(time_t *out);
bool hw_clock_set(time_t now);
bool hw_display_ready(void);
uint8_t hw_wifi_scan(hw_wifi_ap_t *out, uint8_t max_ap);
bool hw_wifi_connect(const char *ssid, const char *pass);
void hw_wifi_disconnect(void);
hw_wifi_state_t hw_wifi_status(void);

#define HW_STORAGE_MAGIC 0x4445434B /* 'DECK' */
#define HW_STORAGE_VERSION 1

typedef enum {
    HW_STORAGE_BACKEND_NONE = 0,
    HW_STORAGE_BACKEND_SD,
    HW_STORAGE_BACKEND_NVS,
    HW_STORAGE_BACKEND_HOST,
} hw_storage_backend_t;

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t  backlight_pct;
    uint8_t  sleep_minutes;
    uint8_t  idle_minutes;
    bool     night_dim;
    char     wifi_ssid[HW_WIFI_SSID_LEN];
    char     wifi_pass[64];
    bool     wifi_autoconnect;
    uint8_t  wifi_saved_count;
    hw_wifi_login_t wifi_saved[HW_WIFI_SAVED_MAX];
    char     wifi_last_ssid[HW_WIFI_SSID_LEN];
    uint32_t crc32;
} hw_persisted_settings_t;

#ifndef DECK_STORAGE_FORMAT_JSON
#define DECK_STORAGE_FORMAT_JSON 1
#endif

typedef enum {
    HW_STORAGE_FORMAT_BIN = 0,
    HW_STORAGE_FORMAT_JSON = 1,
} hw_storage_format_t;

bool hw_storage_init(void);
hw_storage_backend_t hw_storage_get_backend(void);
const char *hw_storage_get_backend_name(void);
hw_storage_format_t hw_storage_get_format(void);
const char *hw_storage_get_format_name(void);
bool hw_storage_load_settings(hw_persisted_settings_t *out);
bool hw_storage_save_settings(const hw_persisted_settings_t *in);
bool hw_storage_read_raw(const char *filename, void *buf, size_t max_len, size_t *out_len);
bool hw_storage_write_raw(const char *filename, const void *buf, size_t len);
const char *hw_storage_get_filename(const char *ext);

#ifdef __cplusplus
}
#endif

#endif
