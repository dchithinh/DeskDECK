#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_sleep.h"
#include "ui_sm.h"

#include "lvgl.h"
#include <assert.h>
#include <stdio.h>

static uint8_t s_buf[480 * 480 * 4];
static uint32_t s_now;
static bool s_pressed;
static int s_clicks;

static uint32_t test_ticks(void) { return s_now; }
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *p)
{
    (void)a;
    (void)p;
    lv_display_flush_ready(d);
}
static void read_touch(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->state = s_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    data->point.x = 240;
    data->point.y = 240;
}
static void clicked(lv_event_t *e)
{
    (void)e;
    s_clicks++;
}
static void advance(uint32_t ms)
{
    s_now += ms;
    (void)lv_timer_handler();
}

int main(void)
{
    lv_display_t *display;
    lv_indev_t *touch;
    lv_obj_t *button;
    deck_id_t sid;
    deck_id_t fid;
    deck_obj_t settings;
    deck_obj_t focus;
    deck_act_arg_t arg;

    lv_init();
    lv_tick_set_cb(test_ticks);
    display = lv_display_create(480, 480);
    assert(display != NULL);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(display, s_buf, NULL, sizeof(s_buf), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display, flush);
    touch = lv_indev_create();
    lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(touch, display);
    lv_indev_set_read_cb(touch, read_touch);

    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");
    board_init();
    assert(board_display_start());
    hw_init();
    deck_init();
    ui_init();
    sid = deck_find(DECK_TYPE_SETTINGS);
    fid = deck_create(DECK_TYPE_FOCUS, "Focus");
    assert(deck_get_obj(sid, &settings));
    arg.u8 = 2;
    assert(deck_action(sid, DECK_ACT_SET_SLEEP, &arg));
    button = lv_button_create(lv_screen_active());
    lv_obj_set_size(button, 200, 200);
    lv_obj_center(button);
    lv_obj_add_event_cb(button, clicked, LV_EVENT_CLICKED, NULL);

    advance(119000);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    advance(1000);
    assert(hw_backlight_get() == 0);

    s_pressed = true;
    lv_indev_read(touch);
    assert(s_clicks == 0);
    s_pressed = false;
    lv_indev_read(touch);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    assert(s_clicks == 0);
    s_pressed = true;
    lv_indev_read(touch);
    s_pressed = false;
    lv_indev_read(touch);
    assert(s_clicks == 1);

    advance(120000);
    assert(hw_backlight_get() == 0);
    arg.u8 = 0;
    assert(deck_action(sid, DECK_ACT_SET_SLEEP, &arg));
    advance(200);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    advance(300000);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);

    assert(deck_get_obj(fid, &focus));
    focus.attr.focus.timer.run = true;
    assert(deck_ingest(fid, &focus));
    arg.u8 = 2;
    assert(deck_action(sid, DECK_ACT_SET_SLEEP, &arg));
    advance(120000);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    assert(deck_get_obj(fid, &focus));
    focus.attr.focus.timer.phase = DECK_FOCUS_SHORT_BREAK;
    assert(deck_ingest(fid, &focus));
    advance(120000);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    assert(deck_get_obj(fid, &focus));
    focus.attr.focus.timer.phase = DECK_FOCUS_LONG_BREAK;
    assert(deck_ingest(fid, &focus));
    advance(120000);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);

    assert(deck_get_obj(fid, &focus));
    focus.attr.focus.timer.run = false;
    assert(deck_ingest(fid, &focus));
    advance(200);
    advance(120000);
    assert(hw_backlight_get() == 0);
    assert(deck_get_obj(fid, &focus));
    focus.attr.focus.timer.run = true;
    assert(deck_ingest(fid, &focus));
    advance(200);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);

    assert(deck_get_obj(fid, &focus));
    focus.attr.focus.timer.run = false;
    assert(deck_ingest(fid, &focus));
    advance(200);
    arg.u8 = 35;
    assert(deck_action(sid, DECK_ACT_SET_BACKLIGHT, &arg));
    advance(120000);
    assert(hw_backlight_get() == 0);
    s_pressed = true;
    lv_indev_read(touch);
    s_pressed = false;
    lv_indev_read(touch);
    assert(hw_backlight_get() == 35);

    ui_sleep_set_wake_lock(1u << 1, true);
    advance(120000);
    assert(hw_backlight_get() == 35);
    ui_sleep_set_wake_lock(1u << 1, false);
    advance(200);
    advance(120000);
    assert(hw_backlight_get() == 0);

    s_pressed = true;
    lv_indev_read(touch);
    s_pressed = false;
    lv_indev_read(touch);
    {
        lv_obj_t *tile = lv_button_create(lv_screen_active());
        lv_obj_set_size(tile, 200, 200);
        lv_obj_center(tile);
        lv_obj_update_layout(lv_screen_active());
        s_pressed = true;
        lv_indev_read(touch);
        lv_obj_delete(tile);
        s_pressed = false;
        lv_indev_read(touch);
        advance(200);
        advance(120000);
        assert(hw_backlight_get() == 0);
    }

    s_pressed = true;
    lv_indev_read(touch);
    s_pressed = false;
    lv_indev_read(touch);
    arg.u8 = 2;
    assert(deck_action(sid, DECK_ACT_SET_IDLE, &arg));
    arg.u8 = 10;
    assert(deck_action(sid, DECK_ACT_SET_SLEEP, &arg));
    assert(deck_get_obj(sid, &settings));
    advance(200);
    advance(120000);
    assert(ui_sm_state() == STATE_IDLE_WEATHER);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    advance(600000);
    assert(hw_backlight_get() == 0);

    s_pressed = true;
    lv_indev_read(touch);
    s_pressed = false;
    lv_indev_read(touch);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    assert(ui_sm_state() == STATE_IDLE_WEATHER);
    advance(200);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    assert(ui_sm_state() == STATE_IDLE_WEATHER);
    advance(599000);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    assert(ui_sm_state() == STATE_IDLE_WEATHER);
    advance(1000);
    assert(hw_backlight_get() == 0);
    assert(ui_sm_state() == STATE_IDLE_WEATHER);

    s_pressed = true;
    lv_indev_read(touch);
    s_pressed = false;
    lv_indev_read(touch);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    assert(ui_sm_state() == STATE_IDLE_WEATHER);
    s_pressed = true;
    lv_indev_read(touch);
    s_pressed = false;
    lv_indev_read(touch);
    advance(200);
    assert(ui_sm_state() == STATE_HOME);

    arg.u8 = 0;
    assert(deck_action(sid, DECK_ACT_SET_SLEEP, &arg));
    advance(200);
    advance(120000);
    assert(ui_sm_state() == STATE_IDLE_WEATHER);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    advance(600000);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);
    assert(ui_sm_state() == STATE_IDLE_WEATHER);

    s_pressed = true;
    lv_indev_read(touch);
    s_pressed = false;
    lv_indev_read(touch);
    advance(200);
    assert(deck_get_obj(fid, &focus));
    focus.attr.focus.timer.run = true;
    assert(deck_ingest(fid, &focus));
    arg.u8 = 10;
    assert(deck_action(sid, DECK_ACT_SET_SLEEP, &arg));
    advance(200);
    advance(120000);
    assert(ui_sm_state() != STATE_IDLE_WEATHER);
    assert(hw_backlight_get() == settings.attr.settings.display.backlight_pct);

    printf("Display sleep and wake passed\n");
    return 0;
}
