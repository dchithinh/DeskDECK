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

typedef struct {
    char ssid[HW_WIFI_SSID_LEN];
    int8_t rssi;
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
void hw_backlight_set(uint8_t pct);
uint8_t hw_backlight_get(void);
void hw_audio_beep(void);
bool hw_climate_read(hw_climate_t *out);
bool hw_power_read(hw_power_t *out);
bool hw_clock_get(time_t *out);
bool hw_clock_set(time_t now);
bool hw_display_ready(void);
uint8_t hw_wifi_scan(hw_wifi_ap_t *out, uint8_t max_ap);
bool hw_wifi_connect(const char *ssid, const char *pass);
hw_wifi_state_t hw_wifi_status(void);

#ifdef __cplusplus
}
#endif

#endif
