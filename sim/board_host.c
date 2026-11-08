#include "board/board.h"

static bool s_disp;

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
