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
        { "Desk Network", -45 },
        { "Home 5G", -52 },
        { "Studio Guest", -68 },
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
    if (pass != NULL) {
        strncpy(s_sim_last_pass, pass, sizeof(s_sim_last_pass) - 1);
        s_sim_last_pass[sizeof(s_sim_last_pass) - 1] = '\0';
    } else {
        s_sim_last_pass[0] = '\0';
    }
    return true;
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
