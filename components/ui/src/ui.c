#include "ui/ui.h"

#include "board/board.h"
#include "hal/hal.h"
#include "ui_priv.h"
#include "ui_scr.h"
#include "ui_sm.h"
#include "ui_sleep.h"

#include "lvgl.h"

static void on_timer(lv_timer_t *t)
{
    (void)t;
    ui_sm_post(EVENT_TICK);
    ui_sleep_tick();
}

#ifdef UI_SIM
uint32_t ui_test_tick_period(void)
{
    return UI_TICK_PERIOD_MS;
}
#endif

void ui_init(void)
{
    if (!hw_display_ready()) {
        return;
    }
    if (!board_display_lock(1000)) {
        return;
    }
    ui_scr_reg_all();
    ui_sm_init();
    ui_sm_post(EVENT_BOOT);
    ui_sleep_init();
    lv_timer_create(on_timer, UI_TICK_PERIOD_MS, NULL);
    board_display_unlock();
}
