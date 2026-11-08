#include "ui/ui.h"

#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui_scr.h"
#include "ui_sm.h"

#include "lvgl.h"

static void on_timer(lv_timer_t *t)
{
    (void)t;
    deck_poll();
    ui_sm_post(EVENT_TICK);
}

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
    lv_timer_create(on_timer, 200, NULL);
    board_display_unlock();
}
