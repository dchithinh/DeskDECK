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

uint8_t hw_wifi_scan(hw_wifi_ap_t *out, uint8_t max_ap)
{
    static const hw_wifi_ap_t defaults[] = {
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

bool hw_wifi_connect(const char *ssid, const char *pass)
{
    return board_wifi_connect(ssid, pass);
}

hw_wifi_state_t hw_wifi_status(void)
{
    return (hw_wifi_state_t)board_wifi_status();
}
