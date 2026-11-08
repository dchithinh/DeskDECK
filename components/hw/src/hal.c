#include "hal/hal.h"

#include "board/board.h"

#include <math.h>
#include <stdlib.h>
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
    return true;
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
