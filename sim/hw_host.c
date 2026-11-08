#include "hal/hal.h"

#include "board/board.h"

static uint8_t s_backlight = 80;

bool hw_init(void)
{
    s_backlight = 80;
    return true;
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
