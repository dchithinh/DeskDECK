#include "ui_sleep.h"

#include "deck/deck.h"
#include "hal/hal.h"
#include "lvgl.h"
#include "ui_sm.h"

#include <stdbool.h>
#include <stdint.h>

static lv_obj_t *s_cover;
static uint32_t s_last_touch;
static bool s_asleep;
static bool s_waking;
static bool s_pressed;
static bool s_was_inhibited;
static uint32_t s_wake_locks;
static uint32_t s_idle_shown_at;

#define UI_SLEEP_LOCK_FOCUS 1u

static bool settings_get(deck_obj_t *out)
{
    return deck_get_obj(deck_find(DECK_TYPE_SETTINGS), out);
}

static bool focus_running(void)
{
    deck_obj_t focus;
    return deck_get_obj(deck_find(DECK_TYPE_FOCUS), &focus) && focus.attr.focus.timer.run;
}

static void wake_display(void)
{
    deck_obj_t settings;
    if (!s_asleep) {
        return;
    }
    if (settings_get(&settings)) {
        hw_backlight_set(settings.attr.settings.display.backlight_pct);
    }
    s_asleep = false;
    s_waking = false;
    lv_obj_add_flag(s_cover, LV_OBJ_FLAG_HIDDEN);
    s_last_touch = lv_tick_get();
    if (ui_sm_state() == STATE_IDLE_WEATHER) {
        s_idle_shown_at = s_last_touch;
    }
}

static void on_pointer(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_PRESSED) {
        s_pressed = true;
        if (s_asleep) {
            deck_obj_t settings;
            if (settings_get(&settings)) {
                hw_backlight_set(settings.attr.settings.display.backlight_pct);
            }
            s_waking = true;
        } else {
            s_last_touch = lv_tick_get();
        }
    } else if (code == LV_EVENT_RELEASED) {
        s_pressed = false;
        if (s_waking) {
            wake_display();
        } else {
            s_last_touch = lv_tick_get();
            if (ui_sm_state() == STATE_IDLE_WEATHER) {
                s_idle_shown_at = 0;
                ui_sm_post(EVENT_IDLE_DISMISS);
            }
        }
    }
}

void ui_sleep_init(void)
{
    lv_display_t *display = lv_display_get_default();
    lv_indev_t *indev = NULL;
    lv_obj_t *layer;

    if (display == NULL) {
        return;
    }
    layer = lv_display_get_layer_sys(display);
    s_cover = lv_obj_create(layer);
    lv_obj_set_size(s_cover, lv_display_get_horizontal_resolution(display),
                    lv_display_get_vertical_resolution(display));
    lv_obj_set_pos(s_cover, 0, 0);
    lv_obj_set_style_bg_color(s_cover, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_cover, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_cover, 0, 0);
    lv_obj_set_style_radius(s_cover, 0, 0);
    lv_obj_set_style_pad_all(s_cover, 0, 0);
    lv_obj_set_scrollable(s_cover, false);
    lv_obj_set_clickable(s_cover, true);
    lv_obj_add_flag(s_cover, LV_OBJ_FLAG_HIDDEN);

    s_last_touch = lv_tick_get();
    s_asleep = false;
    s_waking = false;
    s_pressed = false;
    s_was_inhibited = false;
    s_wake_locks = 0;
    s_idle_shown_at = 0;
    while ((indev = lv_indev_get_next(indev)) != NULL) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_POINTER) {
            lv_indev_add_event_cb(indev, on_pointer, LV_EVENT_PRESSED, NULL);
            lv_indev_add_event_cb(indev, on_pointer, LV_EVENT_RELEASED, NULL);
        }
    }
}

void ui_sleep_tick(void)
{
    deck_obj_t settings;
    bool inhibited;
    bool physically_pressed = false;
    lv_indev_t *indev = NULL;
    uint32_t now = lv_tick_get();

    if (s_cover == NULL || !settings_get(&settings)) {
        return;
    }
    while ((indev = lv_indev_get_next(indev)) != NULL) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_POINTER &&
            lv_indev_get_state(indev) == LV_INDEV_STATE_PRESSED) {
            physically_pressed = true;
        }
    }
    if (physically_pressed != s_pressed) {
        s_pressed = physically_pressed;
        s_last_touch = now;
        if (!s_pressed && s_waking) {
            wake_display();
        }
    }
    ui_sleep_set_wake_lock(UI_SLEEP_LOCK_FOCUS, focus_running());
    inhibited = s_wake_locks != 0;
    if (inhibited != s_was_inhibited) {
        s_was_inhibited = inhibited;
        s_last_touch = now;
    }
    if (inhibited) {
        wake_display();
        s_last_touch = now;
        return;
    }
    if (settings.attr.settings.idle.min == 0 && settings.attr.settings.sleep.min == 0) {
        wake_display();
        s_last_touch = now;
        return;
    }
    if (s_asleep || s_pressed) {
        return;
    }
    if (ui_sm_state() == STATE_IDLE_WEATHER) {
        if (settings.attr.settings.sleep.min == 0) {
            return;
        }
        if (lv_tick_elaps(s_idle_shown_at) >=
                (uint32_t)settings.attr.settings.sleep.min * 60000u) {
            lv_obj_remove_flag(s_cover, LV_OBJ_FLAG_HIDDEN);
            s_asleep = true;
            hw_backlight_set(0);
        }
        return;
    }
    if (settings.attr.settings.idle.min != 0) {
        if (lv_tick_elaps(s_last_touch) >=
                (uint32_t)settings.attr.settings.idle.min * 60000u) {
            if (s_idle_shown_at == 0) {
                s_idle_shown_at = now;
                ui_sm_post(EVENT_OPEN_IDLE_WEATHER);
            }
        }
        return;
    }
    if (lv_tick_elaps(s_last_touch) >=
            (uint32_t)settings.attr.settings.sleep.min * 60000u) {
        lv_obj_remove_flag(s_cover, LV_OBJ_FLAG_HIDDEN);
        s_asleep = true;
        hw_backlight_set(0);
    }
}

void ui_sleep_set_wake_lock(uint32_t reason, bool held)
{
    if (held) {
        s_wake_locks |= reason;
    } else {
        s_wake_locks &= ~reason;
    }
}
