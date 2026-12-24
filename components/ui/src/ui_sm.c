#include "ui_sm.h"
#include "ui_theme.h"

#include "hal/hal.h"
#include "lvgl.h"
#include "ui_priv.h"
#include "ui_scr.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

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
    { STATE_HOME, EVENT_OPEN_CAMERA, NULL, action_nop, STATE_CAMERA },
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
    { STATE_CAMERA, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_HOME, EVENT_OPEN_WEATHER, NULL, action_nop, STATE_WEATHER },
    { STATE_WEATHER, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_WEATHER, EVENT_OPEN_WEATHER_SETTINGS, NULL, action_nop, STATE_WEATHER_SETTINGS },
    { STATE_WEATHER_SETTINGS, EVENT_OPEN_WEATHER, NULL, action_nop, STATE_WEATHER },
    { STATE_WEATHER_SETTINGS, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_HOME, EVENT_OPEN_CREW, NULL, action_nop, STATE_CREW },
    { STATE_CREW, EVENT_OPEN_HOME, NULL, action_nop, STATE_HOME },
    { STATE_CREW, EVENT_OPEN_FOCUS, NULL, action_nop, STATE_FOCUS },
    { STATE_CREW, EVENT_OPEN_WEATHER, NULL, action_nop, STATE_WEATHER },
    { STATE_CREW, EVENT_OPEN_SETTINGS, NULL, action_nop, STATE_SETTINGS },
    { STATE_CREW, EVENT_OPEN_CAMERA_SETUP, NULL, action_nop, STATE_CAMERA_SETUP },
    { STATE_CREW, EVENT_OPEN_ROOM, NULL, action_nop, STATE_ROOM },
    { STATE_CREW, EVENT_OPEN_MUSIC, NULL, action_nop, STATE_MUSIC },
};

/* Screen change cross-fade: before the old screen is torn down, take a snapshot of it (one
   RGB565 frame, allocated in PSRAM) and show it behind the content root while the new screen
   fades in on top; drop it when the fade is done. Without this the new screen fades in over a
   bare background and the change looks like a flash rather than a transition.

   The snapshot is also kept after the fade, on a short "back stack": swiping back from a
   screen shows the screen you go back to under your finger (figma .swipe-under). */
#if LV_USE_SNAPSHOT
#define BACK_DEPTH 3

typedef struct {
    sm_state_t state;
    lv_draw_buf_t *buf;
    lv_point_t pos;
} back_snap_t;

static lv_obj_t *s_ghost;
static lv_draw_buf_t *s_ghost_buf;
static lv_point_t s_ghost_pos;
static sm_state_t s_ghost_keep = STATE_NONE; /* push the ghost on the back stack after the fade */
static lv_timer_t *s_ghost_timer;
static back_snap_t s_back[BACK_DEPTH];
static uint8_t s_back_n;

static void back_free(back_snap_t *b)
{
    if (b->buf != NULL) {
        lv_draw_buf_destroy(b->buf);
    }
    b->buf = NULL;
    b->state = STATE_NONE;
}

static void back_clear(void)
{
    while (s_back_n > 0) {
        back_free(&s_back[--s_back_n]);
    }
}

static void back_push(sm_state_t state, lv_draw_buf_t *buf, lv_point_t pos)
{
    if (s_back_n == BACK_DEPTH) {
        back_free(&s_back[0]);
        memmove(&s_back[0], &s_back[1], sizeof(s_back[0]) * (BACK_DEPTH - 1));
        s_back_n--;
    }
    s_back[s_back_n].state = state;
    s_back[s_back_n].buf = buf;
    s_back[s_back_n].pos = pos;
    s_back_n++;
}

static const back_snap_t *back_top(void)
{
    return s_back_n > 0 ? &s_back[s_back_n - 1] : NULL;
}

static void back_pop(void)
{
    if (s_back_n > 0) {
        back_free(&s_back[--s_back_n]);
    }
}

static void ghost_drop(void)
{
    if (s_ghost_timer != NULL) {
        lv_timer_delete(s_ghost_timer);
        s_ghost_timer = NULL;
    }
    if (s_ghost != NULL) {
        lv_obj_delete(s_ghost);
        s_ghost = NULL;
    }
    if (s_ghost_buf != NULL) {
        if (s_ghost_keep != STATE_NONE) {
            back_push(s_ghost_keep, s_ghost_buf, s_ghost_pos);
        } else {
            lv_draw_buf_destroy(s_ghost_buf);
        }
        s_ghost_buf = NULL;
    }
    s_ghost_keep = STATE_NONE;
}

static void ghost_timer_cb(lv_timer_t *t)
{
    (void)t;
    s_ghost_timer = NULL; /* one-shot timer deletes itself */
    ghost_drop();
}

/* Snapshot the content root as an opaque RGB565 frame (RGB565 has no alpha: a transparent
   root gets the screen colour while capturing). */
static lv_draw_buf_t *snap_root(lv_point_t *pos)
{
    lv_obj_t *root = ui_content();
    lv_obj_t *scr = lv_screen_active();
    lv_style_value_t v;
    lv_draw_buf_t *buf;
    bool had_color;
    bool had_opa;
    lv_area_t a;

    if (root == NULL || lv_obj_get_child_count(root) == 0) {
        return NULL;
    }
    had_color = lv_obj_get_local_style_prop(root, LV_STYLE_BG_COLOR, &v, 0) == LV_STYLE_RES_FOUND;
    had_opa = lv_obj_get_local_style_prop(root, LV_STYLE_BG_OPA, &v, 0) == LV_STYLE_RES_FOUND;
    if (lv_obj_get_style_bg_opa(root, 0) < LV_OPA_COVER) {
        lv_obj_set_style_bg_color(root, lv_obj_get_style_bg_color(scr, 0), 0);
        lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
        buf = lv_snapshot_take(root, LV_COLOR_FORMAT_RGB565);
        if (!had_color) (void)lv_obj_remove_local_style_prop(root, LV_STYLE_BG_COLOR, 0);
        if (!had_opa) (void)lv_obj_remove_local_style_prop(root, LV_STYLE_BG_OPA, 0);
        else lv_obj_set_style_bg_opa(root, LV_OPA_TRANSP, 0);
    } else {
        buf = lv_snapshot_take(root, LV_COLOR_FORMAT_RGB565);
    }
    lv_obj_get_coords(root, &a);
    pos->x = a.x1;
    pos->y = a.y1;
    return buf;
}

static void ghost_capture(sm_state_t keep_as)
{
    lv_obj_t *root = ui_content();

    ghost_drop();
    s_ghost_buf = snap_root(&s_ghost_pos);
    if (s_ghost_buf == NULL) {
        return; /* out of memory or empty: plain fade */
    }
    s_ghost_keep = keep_as;
    s_ghost = lv_image_create(lv_screen_active());
    lv_obj_set_clickable(s_ghost, false);
    lv_image_set_src(s_ghost, s_ghost_buf);
    lv_obj_set_pos(s_ghost, s_ghost_pos.x, s_ghost_pos.y);
    lv_obj_move_to_index(s_ghost, (int32_t)lv_obj_get_index(root));
}

static void ghost_release_after(uint32_t ms)
{
    if (s_ghost == NULL) {
        return;
    }
    s_ghost_timer = lv_timer_create(ghost_timer_cb, ms, NULL);
    lv_timer_set_repeat_count(s_ghost_timer, 1);
}
#else
static void ghost_capture(sm_state_t keep_as) { (void)keep_as; }
static void ghost_release_after(uint32_t ms) { (void)ms; }
static void ghost_drop(void) {}
static void back_clear(void) {}
#endif

/* ---- swipe back -------------------------------------------------------------------------
   Drag right from the left edge of any screen whose title bar registered a back target
   (figma: SWIPE_EDGE 30, SWIPE_COMMIT 150). While dragging, the current screen is shown as a
   snapshot that follows the finger and the screen you go back to sits under it, dimmed and
   slightly to the left. Past the commit point the screen slides out, the back action runs,
   and the screen you return to appears without its entry animation (it is already in view). */
#define SWIPE_EDGE_W 22
#define SWIPE_COMMIT 150
#define SWIPE_UNDER_SHIFT 120

static lv_obj_t *s_back_obj;     /* receives LV_EVENT_SHORT_CLICKED = go back */
static lv_obj_t *s_edge;         /* invisible strip at the left edge that starts a swipe */
static lv_obj_t *s_sw_under;
static lv_obj_t *s_sw_dim;
static lv_obj_t *s_sw_shade;
static lv_obj_t *s_sw_cur;
static lv_draw_buf_t *s_sw_cur_buf;
static lv_point_t s_sw_cur_pos;
static int32_t s_sw_x0;
static int32_t s_sw_dx;
static bool s_sw_drag;
static bool s_sw_enabled = true;
static bool s_no_enter;          /* the next screen skips its entry animation */
static lv_timer_t *s_sw_safety;
static uint8_t s_hints_left = 3;
static lv_obj_t *s_hint;

static void swipe_teardown(void)
{
    if (s_sw_safety != NULL) {
        lv_timer_delete(s_sw_safety);
        s_sw_safety = NULL;
    }
    if (s_sw_under != NULL) {
        lv_anim_delete(s_sw_under, NULL);
        lv_obj_delete(s_sw_under);
        s_sw_under = NULL;
    }
    if (s_sw_dim != NULL) {
        lv_obj_delete(s_sw_dim);
        s_sw_dim = NULL;
    }
    if (s_sw_shade != NULL) {
        lv_obj_delete(s_sw_shade);
        s_sw_shade = NULL;
    }
    if (s_sw_cur != NULL) {
        lv_anim_delete(s_sw_cur, NULL);
        lv_obj_delete(s_sw_cur);
        s_sw_cur = NULL;
    }
    if (s_sw_cur_buf != NULL) {
        lv_draw_buf_destroy(s_sw_cur_buf);
        s_sw_cur_buf = NULL;
    }
    s_sw_drag = false;
    s_sw_dx = 0;
    if (ui_content() != NULL) {
        lv_obj_set_hidden(ui_content(), false);
    }
}

static void swipe_set_dx(int32_t dx)
{
    int32_t f256;

    if (dx < 0) dx = 0;
    if (dx > 480) dx = 480;
    s_sw_dx = dx;
    f256 = (dx * 256) / 480;
    if (s_sw_cur != NULL) {
        lv_obj_set_x(s_sw_cur, s_sw_cur_pos.x + dx);
    }
    if (s_sw_shade != NULL) {
        lv_obj_set_x(s_sw_shade, s_sw_cur_pos.x + dx - 14);
    }
    if (s_sw_under != NULL) {
        lv_obj_set_style_translate_x(s_sw_under, -(SWIPE_UNDER_SHIFT * (256 - f256)) / 256, 0);
    }
    if (s_sw_dim != NULL) {
        lv_obj_set_style_bg_opa(s_sw_dim, (lv_opa_t)((97 * (256 - f256)) / 256), 0);
    }
}

static bool swipe_begin(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_t *root = ui_content();
    const lv_draw_buf_t *under_buf = NULL;
    lv_point_t under_pos = { 0, 0 };

    if (root == NULL) {
        return false;
    }
#if LV_USE_SNAPSHOT
    ghost_drop();
    s_sw_cur_buf = snap_root(&s_sw_cur_pos);
    if (back_top() != NULL) {
        under_buf = back_top()->buf;
        under_pos = back_top()->pos;
    }
#endif
    if (s_sw_cur_buf == NULL) {
        return false;
    }
    /* the screen we go back to (or plain paper when we have no snapshot of it) */
    if (under_buf != NULL) {
        s_sw_under = lv_image_create(scr);
        lv_image_set_src(s_sw_under, under_buf);
        lv_obj_set_pos(s_sw_under, under_pos.x, under_pos.y);
    } else {
        s_sw_under = lv_obj_create(scr);
        ui_strip(s_sw_under);
        lv_obj_set_size(s_sw_under, 480, 480);
        lv_obj_set_style_bg_color(s_sw_under, ui_col(COL_V_PAPER), 0);
        lv_obj_set_style_bg_opa(s_sw_under, LV_OPA_COVER, 0);
    }
    lv_obj_set_clickable(s_sw_under, false);
    s_sw_dim = lv_obj_create(scr);
    ui_strip(s_sw_dim);
    lv_obj_set_clickable(s_sw_dim, false);
    lv_obj_set_size(s_sw_dim, 480, 480);
    lv_obj_set_style_bg_color(s_sw_dim, ui_col(0x142536), 0);
    /* soft shadow on the left edge of the screen being pulled away */
    s_sw_shade = lv_obj_create(scr);
    ui_strip(s_sw_shade);
    lv_obj_set_clickable(s_sw_shade, false);
    lv_obj_set_size(s_sw_shade, 14, lv_obj_get_height(root));
    lv_obj_set_y(s_sw_shade, s_sw_cur_pos.y);
    lv_obj_set_style_bg_opa(s_sw_shade, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_sw_shade, ui_col(0x142536), 0);
    lv_obj_set_style_bg_grad_color(s_sw_shade, ui_col(0x142536), 0);
    lv_obj_set_style_bg_main_opa(s_sw_shade, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_grad_opa(s_sw_shade, (lv_opa_t)80, 0);
    lv_obj_set_style_bg_grad_dir(s_sw_shade, LV_GRAD_DIR_HOR, 0);
    s_sw_cur = lv_image_create(scr);
    lv_obj_set_clickable(s_sw_cur, false);
    lv_image_set_src(s_sw_cur, s_sw_cur_buf);
    lv_obj_set_y(s_sw_cur, s_sw_cur_pos.y);
    lv_obj_set_hidden(root, true);
    if (s_edge != NULL) {
        lv_obj_move_foreground(s_edge);
    }
    if (s_hint != NULL) {
        lv_obj_set_hidden(s_hint, true);
    }
    s_sw_drag = true;
    swipe_set_dx(0);
    return true;
}

static void swipe_anim_cb(void *var, int32_t v)
{
    (void)var;
    swipe_set_dx(v);
}

static void swipe_cancel_done(lv_anim_t *a)
{
    (void)a;
    swipe_teardown();
}

static void swipe_safety_cb(lv_timer_t *t)
{
    (void)t;
    s_sw_safety = NULL;
    s_no_enter = false;
    swipe_teardown();
}

static void swipe_commit_done(lv_anim_t *a)
{
    (void)a;
    s_no_enter = true;
    if (s_back_obj != NULL) {
        lv_obj_send_event(s_back_obj, LV_EVENT_SHORT_CLICKED, NULL);
    }
    /* the transition tears the swipe layers down once the new screen is built; if the back
       action does not change the screen, do it here */
    s_sw_safety = lv_timer_create(swipe_safety_cb, 400, NULL);
    lv_timer_set_repeat_count(s_sw_safety, 1);
}

static void swipe_release(void)
{
    lv_anim_t a;
    bool commit = s_sw_dx >= SWIPE_COMMIT;

    lv_anim_init(&a);
    lv_anim_set_var(&a, s_sw_cur);
    lv_anim_set_values(&a, s_sw_dx, commit ? 480 : 0);
    lv_anim_set_duration(&a, commit ? 180 : 200);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&a, swipe_anim_cb);
    lv_anim_set_completed_cb(&a, commit ? swipe_commit_done : swipe_cancel_done);
    s_sw_drag = false;
    lv_anim_start(&a);
}

static void on_edge(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_indev_t *indev = lv_indev_active();
    lv_point_t p;

    if (indev == NULL || (s_sw_cur != NULL && !s_sw_drag)) {
        return; /* a release animation is running */
    }
    lv_indev_get_point(indev, &p);
    if (code == LV_EVENT_PRESSED) {
        s_sw_x0 = p.x;
        s_sw_dx = 0;
    } else if (code == LV_EVENT_PRESSING) {
        int32_t dx = p.x - s_sw_x0;

        if (!s_sw_drag) {
            if (dx < 6 || !s_sw_enabled || s_back_obj == NULL || !swipe_begin()) {
                return;
            }
        }
        swipe_set_dx(dx);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        if (s_sw_drag) {
            swipe_release();
        }
    }
}

static void edge_create(void)
{
    lv_obj_t *root = ui_content();
    lv_area_t a;

    if (root == NULL) {
        return;
    }
    if (s_edge == NULL) {
        s_edge = lv_obj_create(lv_screen_active());
        ui_strip(s_edge);
        lv_obj_set_clickable(s_edge, true);
        lv_obj_set_press_lock(s_edge, true);
        lv_obj_set_scrollable(s_edge, false);
        lv_obj_set_gesture_bubble(s_edge, false);
        lv_obj_set_scroll_chain(s_edge, false);
        lv_obj_add_event_cb(s_edge, on_edge, LV_EVENT_ALL, NULL);
    }
    lv_obj_update_layout(root);
    lv_obj_get_coords(root, &a);
    lv_obj_set_size(s_edge, SWIPE_EDGE_W, 480 - a.y1);
    lv_obj_set_pos(s_edge, 0, a.y1);
}

static void edge_delete(void)
{
    if (s_edge != NULL) {
        lv_obj_delete(s_edge);
        s_edge = NULL;
    }
}

/* figma .edge-hint: a small navy tab peeks out of the left edge, nudges twice and hides */
static void hint_anim_cb(void *var, int32_t t)
{
    int32_t x;
    int32_t opa = 255;

    /* keyframes over 2600 ms: in, two nudges, out (figma @keyframes edge-hint) */
    if (t < 312) { x = -30 + (30 * t) / 312; opa = (255 * t) / 312; }
    else if (t < 780) { x = 0; }
    else if (t < 1040) { x = (8 * (t - 780)) / 260; }
    else if (t < 1300) { x = 8 - (8 * (t - 1040)) / 260; }
    else if (t < 1560) { x = (8 * (t - 1300)) / 260; }
    else if (t < 1820) { x = 8 - (8 * (t - 1560)) / 260; }
    else { x = -(30 * (t - 1820)) / 780; opa = 255 - (255 * (t - 1820)) / 780; }
    lv_obj_set_style_translate_x(var, x, 0);
    lv_obj_set_style_opa(var, (lv_opa_t)(opa < 0 ? 0 : opa), 0);
}

static void hint_done(lv_anim_t *a)
{
    (void)a;
    if (s_hint != NULL) {
        lv_obj_delete(s_hint);
        s_hint = NULL;
    }
    if (s_hints_left > 0) {
        s_hints_left--;
    }
}

static void hint_delete(void)
{
    if (s_hint != NULL) {
        lv_anim_delete(s_hint, NULL);
        lv_obj_delete(s_hint);
        s_hint = NULL;
    }
}

static void hint_show(void)
{
    lv_obj_t *ico;
    lv_anim_t a;

    if (s_hints_left == 0 || s_hint != NULL) {
        return;
    }
    s_hint = lv_obj_create(lv_screen_active());
    ui_strip(s_hint);
    lv_obj_set_clickable(s_hint, false);
    lv_obj_set_size(s_hint, 40, 58);
    lv_obj_set_pos(s_hint, -14, 211);
    lv_obj_set_style_radius(s_hint, 14, 0);
    lv_obj_set_style_bg_color(s_hint, ui_col(0x1B5D78), 0);
    lv_obj_set_style_bg_opa(s_hint, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_hint, 3, 0);
    lv_obj_set_style_border_color(s_hint, ui_col(0x142536), 0);
    lv_obj_set_style_shadow_width(s_hint, 1, 0);
    lv_obj_set_style_shadow_offset_x(s_hint, 3, 0);
    lv_obj_set_style_shadow_offset_y(s_hint, 3, 0);
    lv_obj_set_style_shadow_color(s_hint, ui_col(0x142536), 0);
    lv_obj_set_style_shadow_opa(s_hint, LV_OPA_COVER, 0);
    lv_obj_set_style_opa(s_hint, LV_OPA_TRANSP, 0);
    ico = ui_icon(s_hint, &ui_ico_chevron, 16, 0xFFE6A3);
    lv_obj_align(ico, LV_ALIGN_CENTER, 6, 0);
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_hint);
    lv_anim_set_values(&a, 0, 2600);
    lv_anim_set_duration(&a, 2600);
    lv_anim_set_delay(&a, 500);
    lv_anim_set_exec_cb(&a, hint_anim_cb);
    lv_anim_set_completed_cb(&a, hint_done);
    lv_anim_start(&a);
}

void ui_back_register(lv_obj_t *holder)
{
    s_back_obj = holder;
}

void ui_swipe_enable(bool enable)
{
    s_sw_enabled = enable;
    if (!enable) {
        hint_delete();
    }
}

#ifdef UI_SIM
bool ui_test_swipe_drag(int32_t dx)
{
    if (!s_sw_drag && (s_back_obj == NULL || !s_sw_enabled || !swipe_begin())) {
        return false;
    }
    swipe_set_dx(dx);
    return true;
}

void ui_test_swipe_release(void)
{
    if (s_sw_drag) {
        swipe_release();
    }
}

bool ui_test_swipe_back(int32_t dx)
{
    if (!ui_test_swipe_drag(dx)) {
        return false;
    }
    swipe_release();
    return true;
}

lv_obj_t *ui_test_back_obj(void)
{
    return s_back_obj;
}

uint8_t ui_test_back_depth(void)
{
#if LV_USE_SNAPSHOT
    return s_back_n;
#else
    return 0;
#endif
}
#endif

static void run_exit(sm_state_t state)
{
    const ui_scr_ops_t *ops = ui_scr_ops(state);

    /* a screen change that is not the swipe's own back step (a timer, the idle screen, ...)
       cancels any swipe in progress: its layers show snapshots that are about to go stale */
    if (!s_no_enter) {
        swipe_teardown();
    }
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
    s_back_obj = NULL;
    s_sw_enabled = true;
    hint_delete();
    lv_anim_delete(root, NULL);
    lv_obj_clean(root);
    lv_obj_set_style_translate_x(root, 0, 0);
    lv_obj_set_style_translate_y(root, 0, 0);
    lv_obj_set_style_transform_scale(root, 256, 0);
    lv_obj_set_style_opa(root, LV_OPA_COVER, 0);
    /* The entry animation fades the content in over the screen itself, so the screen colour
       must match the screen being opened. Default to the dark theme; parchment screens
       (Home, the voyage screens) paint it in their on_entry. */
    lv_obj_set_style_bg_color(lv_screen_active(), ui_col(COL_BG), 0);
    ops->on_entry(root);
    if (s_no_enter) {
        swipe_teardown(); /* the snapshots under the finger give way to the real screen */
    } else if (state != STATE_IDLE_WEATHER) {
        ui_anim_in(root, state != STATE_HOME);
    }
    if (s_back_obj != NULL) {
        edge_create();
        lv_obj_move_foreground(s_edge);
        if (!s_no_enter && state != STATE_IDLE_WEATHER) {
            hint_show();
        }
    } else {
        edge_delete();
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
            sm_state_t from = s_state;
            sm_state_t to = s_trans[i].to;
            bool going_back = false;
            bool animated = !s_no_enter && to != STATE_IDLE_WEATHER;

#if LV_USE_SNAPSHOT
            going_back = back_top() != NULL && back_top()->state == to;
#endif
            if (going_back || to == STATE_HOME) {
                /* the stack entry for the screen we return to is stale once it is rebuilt */
                if (s_no_enter) {
                    /* still on screen under the finger: freed by swipe_teardown's caller */
                } else if (to == STATE_HOME) {
                    back_clear();
                }
            }
            if (animated) {
                ghost_capture(going_back || to == STATE_HOME ? STATE_NONE : from);
            } else if (!s_no_enter) {
                ghost_drop();
            }
            run_exit(s_state);
            s_trans[i].action();
            s_state = to;
            run_entry(s_state);
            run_do(s_state);
#if LV_USE_SNAPSHOT
            if (going_back) {
                back_pop();
            } else if (to == STATE_HOME) {
                back_clear();
            }
#endif
            s_no_enter = false;
            if (animated) {
                ghost_release_after(s_state == STATE_HOME ? 440u : 540u);
            }
        } else {
            s_trans[i].action();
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
