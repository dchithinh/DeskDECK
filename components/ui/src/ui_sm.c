#include "ui_sm.h"

#include "hal/hal.h"
#include "lvgl.h"
#include "ui_priv.h"
#include "ui_scr.h"

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    sm_state_t from;
    sm_event_t event;
    bool (*guard)(void);
    void (*action)(void);
    sm_state_t to;
} sm_trans_t;

static sm_state_t s_state = STATE_NONE;
static sm_event_t s_pending = EVENT_NONE;
static sm_state_t s_idle_prev = STATE_HOME;
static bool s_async;

static bool guard_DISPLAY_READY(void)
{
    return hw_display_ready();
}

static void action_boot_ui(void)
{
    ui_chrome_create();
    ui_chrome_paint();
}

static void action_nop(void)
{
}

static const sm_trans_t s_trans[] = {
    { STATE_NONE, EVENT_BOOT, guard_DISPLAY_READY, action_boot_ui, STATE_HOME },
    { STATE_HOME, EVENT_OPEN_FOCUS, NULL, action_nop, STATE_FOCUS },
    { STATE_HOME, EVENT_OPEN_ROOM, NULL, action_nop, STATE_ROOM },
    { STATE_HOME, EVENT_OPEN_MUSIC, NULL, action_nop, STATE_MUSIC },
    { STATE_HOME, EVENT_OPEN_SETTINGS, NULL, action_nop, STATE_SETTINGS },
    { STATE_HOME, EVENT_OPEN_ADD, NULL, action_nop, STATE_ADD },
    { STATE_HOME, EVENT_OPEN_CAMERA, NULL, action_nop, STATE_CAMERA },
    { STATE_ADD, EVENT_OPEN_CAMERA_SETUP, NULL, action_nop, STATE_CAMERA_SETUP },
    { STATE_HOME, EVENT_OPEN_CAMERA_SETUP, NULL, action_nop, STATE_CAMERA_SETUP },
    { STATE_CAMERA, EVENT_OPEN_CAMERA_SETUP, NULL, action_nop, STATE_CAMERA_SETUP },
    { STATE_CAMERA_SETUP, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_CAMERA_SETUP, EVENT_OPEN_CAMERA, NULL, action_nop, STATE_CAMERA },
    { STATE_FOCUS, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_FOCUS, EVENT_OPEN_FOCUS_SETTINGS, NULL, action_nop, STATE_FOCUS_SETTINGS },
    { STATE_FOCUS_SETTINGS, EVENT_OPEN_FOCUS, NULL, action_nop, STATE_FOCUS },
    { STATE_FOCUS_SETTINGS, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_ROOM, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_MUSIC, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_SETTINGS, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_SETTINGS, EVENT_OPEN_WIFI, NULL, action_nop, STATE_WIFI },
    { STATE_SETTINGS, EVENT_OPEN_SLEEP, NULL, action_nop, STATE_SLEEP },
    { STATE_SETTINGS, EVENT_OPEN_INFO, NULL, action_nop, STATE_INFO },
    { STATE_WIFI, EVENT_OPEN_SETTINGS, NULL, action_nop, STATE_SETTINGS },
    { STATE_SLEEP, EVENT_OPEN_SETTINGS, NULL, action_nop, STATE_SETTINGS },
    { STATE_SLEEP, EVENT_OPEN_SLEEP_TIMEOUT, NULL, action_nop, STATE_SLEEP_TIMEOUT },
    { STATE_SLEEP, EVENT_OPEN_IDLE_TIMEOUT, NULL, action_nop, STATE_IDLE_TIMEOUT },
    { STATE_SLEEP_TIMEOUT, EVENT_OPEN_SLEEP, NULL, action_nop, STATE_SLEEP },
    { STATE_SLEEP_TIMEOUT, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_IDLE_TIMEOUT, EVENT_OPEN_SLEEP, NULL, action_nop, STATE_SLEEP },
    { STATE_IDLE_TIMEOUT, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_INFO, EVENT_OPEN_SETTINGS, NULL, action_nop, STATE_SETTINGS },
    { STATE_ADD, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_CAMERA, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_HOME, EVENT_OPEN_WEATHER, NULL, action_nop, STATE_WEATHER },
    { STATE_ADD, EVENT_OPEN_WEATHER, NULL, action_nop, STATE_WEATHER },
    { STATE_WEATHER, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_WEATHER, EVENT_OPEN_WEATHER_SETTINGS, NULL, action_nop, STATE_WEATHER_SETTINGS },
    { STATE_WEATHER_SETTINGS, EVENT_OPEN_WEATHER, NULL, action_nop, STATE_WEATHER },
    { STATE_WEATHER_SETTINGS, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
};

static void run_exit(sm_state_t state)
{
    const ui_scr_ops_t *ops = ui_scr_ops(state);
    if (ops != NULL && ops->on_exit != NULL) {
        ops->on_exit();
    }
}

static void run_entry(sm_state_t state)
{
    const ui_scr_ops_t *ops = ui_scr_ops(state);
    lv_obj_t *root = ui_content();

    if (root == NULL || ops == NULL || ops->on_entry == NULL) {
        return;
    }
    lv_anim_delete(root, NULL);
    lv_obj_clean(root);
    lv_obj_set_style_translate_x(root, 0, 0);
    lv_obj_set_style_translate_y(root, 0, 0);
    lv_obj_set_style_transform_scale(root, 256, 0);
    lv_obj_set_style_opa(root, LV_OPA_COVER, 0);
    ops->on_entry(root);
    if (state != STATE_WEATHER && state != STATE_IDLE_WEATHER) {
        ui_anim_in(root, state != STATE_HOME);
    }
}

static void run_do(sm_state_t state)
{
    const ui_scr_ops_t *ops = ui_scr_ops(state);
    if (ops != NULL && ops->on_do != NULL) {
        ops->on_do();
    }
}

static void ui_sm_dispatch(sm_event_t event)
{
    size_t i;

    if (event == EVENT_TICK) {
        run_do(s_state);
        ui_chrome_paint();
        return;
    }
    if (event == EVENT_NONE) {
        return;
    }
    if (event == EVENT_OPEN_IDLE_WEATHER) {
        if (s_state != STATE_IDLE_WEATHER) {
            s_idle_prev = (s_state == STATE_NONE) ? STATE_HOME : s_state;
            run_exit(s_state);
            s_state = STATE_IDLE_WEATHER;
            run_entry(s_state);
            run_do(s_state);
        }
        return;
    }
    if (event == EVENT_IDLE_DISMISS) {
        if (s_state == STATE_IDLE_WEATHER) {
            sm_state_t to = s_idle_prev;

            if (to == STATE_NONE || to == STATE_IDLE_WEATHER || to >= STATE_COUNT) {
                to = STATE_HOME;
            }
            run_exit(s_state);
            s_state = to;
            run_entry(s_state);
            run_do(s_state);
        }
        return;
    }

    for (i = 0; i < sizeof(s_trans) / sizeof(s_trans[0]); i++) {
        if (s_trans[i].from != s_state || s_trans[i].event != event) {
            continue;
        }
        if (s_trans[i].guard != NULL && !s_trans[i].guard()) {
            continue;
        }
        if (s_trans[i].to != s_state) {
            run_exit(s_state);
        }
        s_trans[i].action();
        if (s_trans[i].to != s_state) {
            s_state = s_trans[i].to;
            run_entry(s_state);
            run_do(s_state);
        }
        return;
    }
}

static void on_async(void *user)
{
    sm_event_t ev;

    (void)user;
    s_async = false;
    ev = s_pending;
    s_pending = EVENT_NONE;
    ui_sm_dispatch(ev);
}

void ui_sm_init(void)
{
    s_state = STATE_NONE;
    s_pending = EVENT_NONE;
    s_idle_prev = STATE_HOME;
    s_async = false;
}

void ui_sm_post(sm_event_t event)
{
    if (event == EVENT_TICK || event == EVENT_BOOT) {
        ui_sm_dispatch(event);
        return;
    }
    if (event == EVENT_NONE) {
        return;
    }
    s_pending = event;
    if (s_async) {
        return;
    }
    s_async = true;
    lv_async_call(on_async, NULL);
}

sm_state_t ui_sm_state(void)
{
    return s_state;
}
