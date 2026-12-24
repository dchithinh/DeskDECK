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
    bool open;
} board_wifi_ap_t;

typedef enum {
    BOARD_WIFI_STATE_DISCONNECTED = 0,
    BOARD_WIFI_STATE_CONNECTING,
    BOARD_WIFI_STATE_CONNECTED,
    BOARD_WIFI_STATE_AUTH_FAIL,
    BOARD_WIFI_STATE_FAIL,
} board_wifi_state_t;

typedef enum {
    BOARD_STORAGE_NONE = 0,
    BOARD_STORAGE_SD,
    BOARD_STORAGE_NVS,
    BOARD_STORAGE_HOST,
} board_storage_type_t;

bool board_init(void);
void board_restart(void);
bool board_display_start(void);
bool board_display_started(void);
bool board_display_lock(uint32_t timeout_ms);
void board_display_unlock(void);
void board_backlight_set(uint8_t pct);
typedef enum {
    BOARD_BUZZ_WORK_END = 0,
    BOARD_BUZZ_SHORT_BREAK_END,
    BOARD_BUZZ_LONG_BREAK_END,
    BOARD_BUZZ_TOUCH,          /* one very short click for a screen tap */
} board_buzzer_pattern_t;
void board_buzzer_init(void);
bool board_buzzer_queue(board_buzzer_pattern_t pattern);
void board_buzzer_lock(void);
void board_buzzer_unlock(void);
bool board_rtc_init(void);
bool board_rtc_get(time_t *out);
bool board_rtc_set(time_t now);
bool board_wifi_init(void);
uint8_t board_wifi_scan(board_wifi_ap_t *out, uint8_t max_ap);
bool board_wifi_connect(const char *ssid, const char *pass);
void board_wifi_disconnect(void);
board_wifi_state_t board_wifi_status(void);

bool board_storage_init(void);
board_storage_type_t board_storage_get_type(void);
const char *board_storage_get_name(void);
bool board_storage_read(void *buf, size_t len);
bool board_storage_write(const void *buf, size_t len);
bool board_storage_read_file(const char *filename, void *buf, size_t max_len, size_t *out_len);
bool board_storage_write_file(const char *filename, const void *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif
