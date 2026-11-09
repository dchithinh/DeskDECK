#ifndef BOARD_BOARD_H
#define BOARD_BOARD_H

#include "board/pins.h"

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BOARD_WIFI_SSID_LEN 32
#define BOARD_WIFI_AP_MAX 6

typedef struct {
    char ssid[BOARD_WIFI_SSID_LEN];
    int8_t rssi;
} board_wifi_ap_t;

typedef enum {
    BOARD_WIFI_STATE_DISCONNECTED = 0,
    BOARD_WIFI_STATE_CONNECTING,
    BOARD_WIFI_STATE_CONNECTED,
    BOARD_WIFI_STATE_AUTH_FAIL,
    BOARD_WIFI_STATE_FAIL,
} board_wifi_state_t;

bool board_init(void);
bool board_display_start(void);
bool board_display_started(void);
bool board_display_lock(uint32_t timeout_ms);
void board_display_unlock(void);
void board_backlight_set(uint8_t pct);
bool board_rtc_init(void);
bool board_rtc_get(time_t *out);
bool board_rtc_set(time_t now);
bool board_wifi_init(void);
uint8_t board_wifi_scan(board_wifi_ap_t *out, uint8_t max_ap);
bool board_wifi_connect(const char *ssid, const char *pass);
board_wifi_state_t board_wifi_status(void);

#ifdef __cplusplus
}
#endif

#endif
