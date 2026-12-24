#include "ui/ui.h"

#include "board/board.h"
#include "hal/hal.h"
#include "ui_priv.h"
#include "ui_scr.h"
#include "ui_sm.h"
#include "ui_sleep.h"

#include "lvgl.h"

/* A short click on every new touch.  LVGL input devices raise no press event
   of their own, so watch the state and catch the moment it goes down. */
static void on_touch_timer(lv_timer_t *t)
{
    static bool was_down;
    lv_indev_t *indev = NULL;
    bool down = false;

    (void)t;
    while ((indev = lv_indev_get_next(indev)) != NULL) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_POINTER &&
                lv_indev_get_state(indev) == LV_INDEV_STATE_PRESSED) {
            down = true;
            break;
        }
    }
    if (down && !was_down) {
        hw_audio_beep();
    }
    was_down = down;
}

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
    lv_timer_create(on_touch_timer, UI_TOUCH_SOUND_MS, NULL);
    board_display_unlock();
}
