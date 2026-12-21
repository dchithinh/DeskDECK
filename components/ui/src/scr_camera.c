#include "ui_scr.h"
#include "scr_camera.h"

#include "deck/deck.h"
#include "camera/camera_client.h"
#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_sleep.h"
#include "ui_theme.h"
#include "ui_camera_stub.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef UI_SIM
#include "esp_heap_caps.h"
#include "esp_log.h"
#endif

#define CAMERA_WAKE_LOCK 2u

/* The live view needs a faster cadence than the global UI tick. 30 ms matches
   the panel's 15 ms refresh with room for one skipped frame. */
#define CAMERA_REFRESH_PERIOD_MS 30

static deck_id_t s_camera_id;
static bool s_editing;
static lv_obj_t *s_fields[6];
static lv_obj_t *s_keyboard;
static lv_obj_t *s_actions;
static lv_obj_t *s_error;
static bool s_testing;
static bool s_test_failed;
static bool s_confirm_failed_save;
static uint32_t s_test_started;
static lv_obj_t *s_preview_image;
static lv_obj_t *s_preview_label;
static lv_obj_t *s_badge;
static lv_image_dsc_t s_image_desc;
static uint8_t *s_image_data;
static uint32_t s_seen_revision;
static lv_timer_t *s_refresh_timer;
static const char s_refresh_tag;
static void on_edit(lv_event_t *e);
static void poll_camera(void);
static void on_refresh_timer(lv_timer_t *timer);
#ifndef UI_SIM
static const char *TAG = "scr_camera";
#endif

/* Parchment screen background + faint grid (figma voyage), matching the settings screens. */
static void voyage_bg(lv_obj_t *root)
{
    lv_obj_set_style_bg_color(lv_screen_active(), ui_col(COL_V_PAPER), 0);
    ui_chrome_set_idle(true);
    ui_voyage_backdrop(root);
}

static void voyage_bg_exit(void)
{
    lv_obj_t *root = ui_content();

    if (root != NULL) {
        lv_obj_set_style_bg_opa(root, LV_OPA_TRANSP, 0);
        ui_voyage_backdrop_remove(root);
    }
    ui_chrome_set_idle(false);
}

void scr_camera_select(deck_id_t id)
{
    s_camera_id = id;
}

void scr_camera_begin_add(void)
{
    s_camera_id = DECK_ID_NONE;
    s_editing = false;
}

static void on_back(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_HOME);
}

static void on_ptz(lv_event_t *e)
{
    /* Direction is in user_data: 0=up, 1=down, 2=left, 3=right. Hold to move,
       release to stop: PRESSED starts a continuous pan/tilt, RELEASED and
       PRESS_LOST stop it. */
    int dir = (int)(intptr_t)lv_event_get_user_data(e);
    bool start = (lv_event_get_code(e) == LV_EVENT_PRESSED);
    camera_client_ptz((camera_ptz_dir_t)dir, start);
}

static void mk_arrow(lv_obj_t *parent, lv_align_t align, int32_t rot, int dir)
{
    lv_obj_t *btn = lv_button_create(parent);
    lv_obj_t *ico;

    ui_strip(btn);
    ui_clickable(btn);
    lv_obj_set_size(btn, 46, 46);
    ui_style_parch_button(btn);
    lv_obj_set_style_radius(btn, 23, 0);
    lv_obj_align(btn, align, 0, align == LV_ALIGN_BOTTOM_MID ? -6 : 0);  /* lift Down so its 3D shadow fits */

    ico = lv_image_create(btn);
    lv_image_set_src(ico, &ui_ico_chevron);
    lv_image_set_pivot(ico, 30, 30);
    lv_image_set_scale(ico, 120);           /* 60px glyph -> ~28px */
    lv_image_set_rotation(ico, rot);        /* chevron base points right */
    lv_obj_set_style_image_recolor(ico, ui_col(COL_V_DEEP), 0);
    lv_obj_set_style_image_recolor_opa(ico, LV_OPA_COVER, 0);
    lv_obj_center(ico);

    lv_obj_add_event_cb(btn, on_ptz, LV_EVENT_PRESSED, (void *)(intptr_t)dir);
    lv_obj_add_event_cb(btn, on_ptz, LV_EVENT_RELEASED, (void *)(intptr_t)dir);
    lv_obj_add_event_cb(btn, on_ptz, LV_EVENT_PRESS_LOST, (void *)(intptr_t)dir);
}

static void enter_camera(lv_obj_t *root)
{
    lv_obj_t *preview, *body, *pad, *hub;
    deck_obj_t camera;
    const char *name = "Camera";
    bool started = false;

    if (!s_image_data) {
#ifdef UI_SIM
        s_image_data = malloc(CAMERA_RENDER_MAX_BYTES);
#else
        s_image_data = heap_caps_malloc(CAMERA_RENDER_MAX_BYTES,
                                        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#endif
    }
    if (s_image_data) {
        memset(s_image_data, 0, CAMERA_RENDER_MAX_BYTES);  /* black until first frame, not noise */
    }
    if (deck_get_obj(s_camera_id, &camera) && camera.type == DECK_TYPE_CAMERA && s_image_data) {
        name = camera.name;
        started = camera_client_start(&camera.attr.camera.config);
    }
    s_seen_revision = 0;
    ui_sleep_set_wake_lock(CAMERA_WAKE_LOCK, true);

    voyage_bg(root);
    ui_title_bar_voyage(root, "SPYGLASS", name, on_back, &ui_ico_settings,
                        on_edit);
    body = lv_obj_create(root);
    ui_strip(body);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_flex_grow(body, 1);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(body, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(body, 10, 0);
    lv_obj_set_style_pad_top(body, 8, 0);
    lv_obj_set_overflow_visible(body, true);

    preview = lv_obj_create(body);
    ui_strip(preview);
    lv_obj_set_size(preview, 320, 240);
    lv_obj_set_style_radius(preview, 28, 0);
    lv_obj_set_style_clip_corner(preview, true, 0);  /* round the camera image/frame to the box corners */
    lv_obj_set_style_bg_color(preview, ui_col(COL_V_NIGHT), 0);
    lv_obj_set_style_bg_opa(preview, LV_OPA_COVER, 0);
    /* Brass bezel to match Figma: 4px brass border, sea-deep outline, 5px rope drop edge. */
    lv_obj_set_style_border_width(preview, 4, 0);
    lv_obj_set_style_border_color(preview, ui_col(COL_V_BRASS), 0);
    lv_obj_set_style_outline_width(preview, 2, 0);
    lv_obj_set_style_outline_color(preview, ui_col(COL_V_DEEP), 0);
    lv_obj_set_style_outline_pad(preview, 0, 0);
    lv_obj_set_style_shadow_width(preview, 1, 0);
    lv_obj_set_style_shadow_offset_y(preview, 5, 0);
    lv_obj_set_style_shadow_spread(preview, 0, 0);
    lv_obj_set_style_shadow_color(preview, ui_col(COL_V_ROPE_DK), 0);
    lv_obj_set_style_shadow_opa(preview, LV_OPA_COVER, 0);
    s_preview_image = lv_image_create(preview);
    lv_obj_set_size(s_preview_image, lv_pct(100), lv_pct(100));
    lv_image_set_inner_align(s_preview_image, LV_IMAGE_ALIGN_CENTER);
    /* Round the frame/image itself so its corners follow the brass bezel. */
    lv_obj_set_style_radius(s_preview_image, 24, 0);
    lv_obj_set_style_clip_corner(s_preview_image, true, 0);
    if (s_image_data != NULL) {
        /* Describe the frame once; poll_camera only swaps header.data. */
        memset(&s_image_desc, 0, sizeof(s_image_desc));
        s_image_desc.header.cf = LV_COLOR_FORMAT_RGB565;
        s_image_desc.header.w = CAMERA_RENDER_MAX_WIDTH;
        s_image_desc.header.h = CAMERA_RENDER_MAX_HEIGHT;
        s_image_desc.header.stride = (uint32_t)CAMERA_RENDER_MAX_WIDTH * 2u;
        s_image_desc.data = s_image_data;
        s_image_desc.data_size = CAMERA_RENDER_MAX_BYTES;
    }
    /* Show the placeholder scene until the first live frame arrives (or if we never connect). */
    lv_image_set_src(s_preview_image, &ui_camera_stub);
    s_preview_label = ui_label(preview, !s_image_data ? "Camera memory unavailable" :
                               started ? "Connecting to camera..." : "Unable to start camera",
                               &ui_font_fredoka_19, COL_V_CREAM);
    lv_obj_center(s_preview_label);

    /* Status badge (Figma): pill at bottom-left, shown only while the stream is LIVE. */
    s_badge = lv_obj_create(preview);
    ui_strip(s_badge);
    lv_obj_set_size(s_badge, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(s_badge, LV_ALIGN_BOTTOM_LEFT, 12, -12);
    lv_obj_set_style_radius(s_badge, 999, 0);
    lv_obj_set_style_bg_color(s_badge, ui_col(COL_V_NIGHT), 0);
    lv_obj_set_style_bg_opa(s_badge, LV_OPA_80, 0);
    lv_obj_set_style_border_width(s_badge, 1, 0);
    lv_obj_set_style_border_color(s_badge, ui_col(COL_V_BRASS), 0);
    lv_obj_set_style_pad_hor(s_badge, 10, 0);
    lv_obj_set_style_pad_ver(s_badge, 6, 0);
    lv_obj_set_flex_flow(s_badge, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_badge, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(s_badge, 7, 0);
    {
        lv_obj_t *dot = lv_obj_create(s_badge);
        ui_strip(dot);
        lv_obj_set_size(dot, 8, 8);
        lv_obj_set_style_radius(dot, 4, 0);
        lv_obj_set_style_bg_color(dot, ui_col(COL_V_GREEN), 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    }
    ui_label(s_badge, "LIVE - 320x240", &ui_font_dm_11, COL_V_CREAM);
    lv_obj_set_hidden(s_badge, true);

    /* PTZ D-pad (cross). Hold an arrow to pan/tilt, release to stop. */
    pad = lv_obj_create(body);
    ui_strip(pad);
    lv_obj_set_size(pad, 160, 106);
    lv_obj_set_overflow_visible(pad, true);  /* let the Down button 3D shadow show */
    hub = lv_obj_create(pad);
    ui_strip(hub);
    lv_obj_set_size(hub, 36, 36);
    lv_obj_center(hub);
    lv_obj_set_style_radius(hub, 18, 0);
    lv_obj_set_style_bg_color(hub, ui_col(COL_V_ROPE), 0);
    lv_obj_set_style_bg_opa(hub, LV_OPA_20, 0);
    mk_arrow(pad, LV_ALIGN_TOP_MID, 2700, 0);    /* up */
    mk_arrow(pad, LV_ALIGN_BOTTOM_MID, 900, 1);  /* down */
    mk_arrow(pad, LV_ALIGN_LEFT_MID, 1800, 2);   /* left */
    mk_arrow(pad, LV_ALIGN_RIGHT_MID, 0, 3);     /* right */

    /* Frames refresh on their own fast timer so the shared UI tick stays slow. */
    if (s_refresh_timer == NULL) {
        s_refresh_timer = lv_timer_create(on_refresh_timer, CAMERA_REFRESH_PERIOD_MS,
                                          (void *)&s_refresh_tag);
    }
}

static void exit_camera(void)
{
    voyage_bg_exit();
    if (s_refresh_timer != NULL) {
        lv_timer_delete(s_refresh_timer);
        s_refresh_timer = NULL;
    }
    camera_client_stop();
    free(s_image_data);
    s_image_data = NULL;
    s_preview_image = NULL;
    s_preview_label = NULL;
    s_badge = NULL;
    ui_sleep_set_wake_lock(CAMERA_WAKE_LOCK, false);
}

static void on_refresh_timer(lv_timer_t *timer)
{
    (void)timer;
    poll_camera();
}

#ifdef UI_SIM
uint32_t ui_test_camera_period(void)
{
    /* Prove a live LVGL timer carries our tag, rather than trusting a flag. */
    for (lv_timer_t *t = lv_timer_get_next(NULL); t != NULL; t = lv_timer_get_next(t)) {
        if (lv_timer_get_user_data(t) == (void *)&s_refresh_tag) {
            return CAMERA_REFRESH_PERIOD_MS;
        }
    }
    return 0u;
}
#endif
static void poll_camera(void)
{
    uint32_t revision = s_seen_revision;
    size_t size;
    uint16_t width, height;
    if (!s_preview_image || !s_image_data) return;
    size = camera_client_copy_frame(s_image_data, CAMERA_RENDER_MAX_BYTES,
                                    &revision, &width, &height);
    if (size && revision != s_seen_revision && width && height) {        /* Same descriptor, new pixels: the source is already registered. */
        if (lv_image_get_src(s_preview_image) != &s_image_desc) {
            s_image_desc.data = s_image_data;
            lv_image_set_src(s_preview_image, &s_image_desc);
        }
        lv_obj_invalidate(s_preview_image);
        lv_obj_set_hidden(s_preview_label, true);
        if (s_badge) lv_obj_set_hidden(s_badge, false);
        s_seen_revision = revision;
    } else if (size && revision != s_seen_revision) {
        lv_label_set_text(s_preview_label, "Invalid camera frame");
        lv_obj_set_hidden(s_preview_label, false);
        if (s_badge) lv_obj_set_hidden(s_badge, true);
        s_seen_revision = revision;
#ifndef UI_SIM
        ESP_LOGW(TAG, "Rejected RGB revision %lu (%u bytes)",
                 (unsigned long)revision, (unsigned)size);
#endif
    } else if (camera_client_status() == CAMERA_CLIENT_RETRYING) {
        if (lv_image_get_src(s_preview_image) != &ui_camera_stub) {
            lv_image_set_src(s_preview_image, &ui_camera_stub);
        }
        lv_label_set_text(s_preview_label, "Reconnecting...");
        lv_obj_set_hidden(s_preview_label, false);
        if (s_badge) lv_obj_set_hidden(s_badge, true);
    } else if (size && !s_seen_revision && camera_client_status() == CAMERA_CLIENT_LIVE) {
        lv_label_set_text(s_preview_label, "Unsupported camera frame");
        lv_obj_set_hidden(s_preview_label, false);
        if (s_badge) lv_obj_set_hidden(s_badge, true);
    }
}

static void on_setup_back(lv_event_t *e)
{
    bool was_editing = s_editing;
    (void)e;
    s_editing = false;
    ui_sm_post(was_editing ? EVENT_OPEN_CAMERA : EVENT_OPEN_HOME);
}

static void on_edit(lv_event_t *e)
{
    (void)e;
    s_editing = true;
    ui_sm_post(EVENT_OPEN_CAMERA_SETUP);
}

static void set_field_active(lv_obj_t *field, bool on)
{
    if (field == NULL) {
        return;
    }
    lv_obj_set_style_border_color(field, ui_col(on ? COL_V_NAVY : COL_V_ROPE), 0);
    lv_obj_set_style_border_opa(field, on ? (lv_opa_t)140 : LV_OPA_COVER, 0);
}

static void on_focus(lv_event_t *e)
{
    lv_obj_t *field = lv_event_get_target(e);
    unsigned i;

    for (i = 0; i < 6; i++) {
        set_field_active(s_fields[i], s_fields[i] == field);
    }
    lv_keyboard_set_textarea(s_keyboard, field);
    lv_obj_set_size(s_keyboard, 480, 200);
    lv_obj_align(s_keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    ui_style_keyboard_voyage(s_keyboard);
    lv_obj_set_hidden(s_keyboard, false);
    lv_obj_move_foreground(s_keyboard);
}

static void dismiss_keyboard(void)
{
    unsigned i;

    if (s_keyboard == NULL) {
        return;
    }
    lv_keyboard_set_textarea(s_keyboard, NULL);
    lv_obj_set_hidden(s_keyboard, true);
    for (i = 0; i < 6; i++) {
        set_field_active(s_fields[i], false);
    }
}

static void on_ready(lv_event_t *e)
{
    (void)e;
    dismiss_keyboard();
}

/* Tap anywhere outside a text field (empty list area, footer, buttons) hides the keyboard. */
static void on_outside_click(lv_event_t *e)
{
    (void)e;
    dismiss_keyboard();
}

static bool form_config(deck_camera_config_t *cfg)
{
    char *end;
    unsigned long port = strtoul(lv_textarea_get_text(s_fields[2]), &end, 10);
    if (*end || port == 0 || port > 65535) return false;
    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->host, sizeof(cfg->host), "%s", lv_textarea_get_text(s_fields[1]));
    cfg->port = (uint16_t)port;
    snprintf(cfg->path, sizeof(cfg->path), "%s", lv_textarea_get_text(s_fields[3]));
    snprintf(cfg->username, sizeof(cfg->username), "%s", lv_textarea_get_text(s_fields[4]));
    snprintf(cfg->password, sizeof(cfg->password), "%s", lv_textarea_get_text(s_fields[5]));
    return deck_camera_config_validate(cfg);
}

static void on_test(lv_event_t *e)
{
    deck_camera_config_t cfg;
    (void)e;
    if (!form_config(&cfg)) {
        lv_label_set_text(s_error, "Check address, port and path");
        return;
    }
    camera_client_stop();
    if (!camera_client_start(&cfg)) {
        lv_label_set_text(s_error, "Unable to start connection");
        return;
    }
    s_testing = true;
    s_test_failed = false;
    s_confirm_failed_save = false;
    s_test_started = lv_tick_get();
    lv_label_set_text(s_error, "Testing camera...");
}

static void poll_setup(void)
{
    if (!s_testing) return;
    if (camera_client_status() == CAMERA_CLIENT_LIVE) {
        uint32_t revision = 0;
        uint16_t width, height;
        size_t size = s_image_data ? camera_client_copy_frame(
            s_image_data, CAMERA_RENDER_MAX_BYTES, &revision, &width, &height) : 0;
        if (size && width && height) {
            s_testing = false;
            camera_client_stop();
            lv_label_set_text(s_error, "Camera stream found");
        }
    }
    if (s_testing && lv_tick_elaps(s_test_started) > 8000) {
        s_testing = false;
        s_test_failed = true;
        camera_client_stop();
        lv_label_set_text(s_error, "No camera stream; check settings");
    }
}

static void exit_setup(void)
{
    voyage_bg_exit();
    s_testing = false;
    camera_client_stop();
    free(s_image_data);
    s_image_data = NULL;
    if (s_keyboard != NULL) {
        lv_obj_delete(s_keyboard);
        s_keyboard = NULL;
    }
    s_actions = NULL;
    s_error = NULL;
}

static void on_save(lv_event_t *e)
{
    deck_camera_config_t cfg = {0};
    const char *name = lv_textarea_get_text(s_fields[0]);
    deck_id_t id;
    (void)e;

    if (!name[0] || strlen(name) >= DECK_NAME_LEN || strchr(name, '"') ||
        strchr(name, '\\') ||
        (deck_find_by_name(DECK_TYPE_CAMERA, name) &&
         (!s_editing || deck_find_by_name(DECK_TYPE_CAMERA, name) != s_camera_id))) {
        lv_label_set_text(s_error, "Choose a unique camera name");
        return;
    }
    if (!form_config(&cfg)) {
        lv_label_set_text(s_error, "Check camera address and path");
        return;
    }
    if (s_test_failed && !s_confirm_failed_save) {
        s_confirm_failed_save = true;
        lv_label_set_text(s_error, "Test failed. Tap Save again to keep camera");
        return;
    }
    id = s_editing ? s_camera_id : deck_create_ext(DECK_TYPE_CAMERA, name, "Office", true);
    if (id == DECK_ID_NONE || !deck_camera_set_config(id, &cfg)) {
        lv_label_set_text(s_error, "Could not save camera");
        return;
    }
    if (s_editing && !deck_camera_set_name(id, name)) {
        lv_label_set_text(s_error, "Could not rename camera");
        return;
    }
    s_camera_id = id;
    s_editing = false;
    ui_sm_post(EVENT_OPEN_HOME);
}

static void on_help_close(lv_event_t *e)
{
    lv_obj_t *modal = lv_event_get_user_data(e);

    if (modal != NULL) {
        lv_obj_delete(modal);
    }
}

/* "?" in the setup title bar: explains what the system supports and how to
   fill each field. Tap the dimmed backdrop or "Got it" to close. */
static void on_help(lv_event_t *e)
{
    lv_obj_t *modal;
    lv_obj_t *card;
    lv_obj_t *scroll;
    lv_obj_t *body;
    lv_obj_t *ok;

    (void)e;

    modal = lv_obj_create(lv_layer_top());
    ui_strip(modal);
    lv_obj_set_size(modal, 480, 480);
    lv_obj_center(modal);
    lv_obj_set_style_bg_color(modal, ui_col(COL_V_NIGHT), 0);
    lv_obj_set_style_bg_opa(modal, LV_OPA_70, 0);
    lv_obj_add_flag(modal, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(modal, on_help_close, LV_EVENT_CLICKED, modal);

    card = lv_obj_create(modal);
    ui_strip(card);
    lv_obj_set_size(card, 410, 372);
    lv_obj_center(card);
    lv_obj_set_style_bg_color(card, ui_col(COL_V_PAPER), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, 18, 0);
    lv_obj_set_style_border_width(card, 2, 0);
    lv_obj_set_style_border_color(card, ui_col(COL_V_ROPE), 0);
    lv_obj_set_style_pad_all(card, 18, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, 12, 0);
    lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);  /* absorb taps so they do not close */
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    ui_label(card, "How to connect", &ui_font_fredoka_19, COL_V_DEEP);

    scroll = lv_obj_create(card);
    ui_strip(scroll);
    lv_obj_set_width(scroll, lv_pct(100));
    lv_obj_set_flex_grow(scroll, 1);
    lv_obj_add_flag(scroll, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(scroll, LV_DIR_VER);

    body = ui_label(scroll,
        "Enter a camera that streams MJPEG over HTTP "
        "(multipart/x-mixed-replace). RTSP and H.264 are not supported.\n\n"
        "IP OR HOSTNAME - camera IP, e.g. 192.168.1.18\n"
        "PORT - stream port, e.g. 8090\n"
        "MJPEG PATH - stream path, e.g. /stream.mjpeg or /?action=stream\n"
        "USERNAME / PASSWORD - only if the camera needs a login\n\n"
        "Tip: a smaller, lower-fps stream is smoother, e.g. ?w=320&fps=10",
        &ui_font_dm_14, COL_V_DEEP);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(body, lv_pct(100));

    ok = lv_button_create(card);
    ui_strip(ok);
    ui_clickable(ok);
    lv_obj_set_width(ok, lv_pct(100));
    lv_obj_set_height(ok, 44);
    ui_style_coral_button(ok);
    lv_obj_set_style_radius(ok, 15, 0);
    lv_obj_center(ui_label(ok, "Got it", &ui_font_fredoka_13, COL_V_CREAM));
    lv_obj_add_event_cb(ok, on_help_close, LV_EVENT_SHORT_CLICKED, modal);
}

static void enter_setup(lv_obj_t *root)
{
    static const char *labels[] = {
        "CAMERA NAME", "IP OR HOSTNAME", "PORT", "MJPEG PATH",
        "USERNAME (OPTIONAL)", "PASSWORD (OPTIONAL)"
    };
    deck_obj_t camera;
    lv_obj_t *list;
    lv_obj_t *footer;
    lv_obj_t *test;
    lv_obj_t *save;
    unsigned i;
    char port[8] = "8081";
    const char *values[] = { "", "10.10.30.104", port, "/", "", "" };

    if (s_editing && deck_get_obj(s_camera_id, &camera)) {
        snprintf(port, sizeof(port), "%u", (unsigned)camera.attr.camera.config.port);
        values[0] = camera.name;
        values[1] = camera.attr.camera.config.host;
        values[3] = camera.attr.camera.config.path;
        values[4] = camera.attr.camera.config.username;
        values[5] = camera.attr.camera.config.password;
    }
    voyage_bg(root);
    ui_title_bar_voyage(root, "SPYGLASS SETUP", s_editing ? "Edit camera" : "Add camera", on_setup_back, NULL, NULL);
    {
        /* Floating round "?" help button at the top-right. */
        lv_obj_t *help = lv_button_create(root);
        ui_strip(help);
        ui_clickable(help);
        lv_obj_add_flag(help, LV_OBJ_FLAG_FLOATING);
        lv_obj_set_size(help, 30, 30);
        lv_obj_align(help, LV_ALIGN_TOP_RIGHT, -10, 38);
        lv_obj_set_style_radius(help, 15, 0);
        lv_obj_set_style_bg_color(help, ui_col(COL_V_PARCH), 0);
        lv_obj_set_style_bg_opa(help, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(help, 2, 0);
        lv_obj_set_style_border_color(help, ui_col(COL_V_ROPE), 0);
        lv_obj_set_style_shadow_width(help, 1, 0);
        lv_obj_set_style_shadow_offset_y(help, 3, 0);
        lv_obj_set_style_shadow_color(help, ui_col(COL_V_ROPE_DK), 0);
        lv_obj_set_style_shadow_opa(help, LV_OPA_COVER, 0);
        lv_obj_center(ui_label(help, "?", &ui_font_fredoka_15, COL_V_DEEP));
        lv_obj_add_event_cb(help, on_help, LV_EVENT_SHORT_CLICKED, NULL);
    }
    s_testing = false;
    s_test_failed = false;
    s_confirm_failed_save = false;
#ifdef UI_SIM
    s_image_data = malloc(CAMERA_RENDER_MAX_BYTES);
#else
    s_image_data = heap_caps_malloc(CAMERA_RENDER_MAX_BYTES,
                                    MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#endif
    list = lv_obj_create(root);
    ui_strip(list);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_flex_grow(list, 1);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 11, 0);
    lv_obj_set_style_pad_top(list, 4, 0);
    lv_obj_set_style_margin_top(list, 22, 0);  /* keep scrolled fields clipped below the ribbon */
    /* Leave room at the bottom so the last field can scroll clear of the floating footer. */
    lv_obj_set_style_pad_bottom(list, 96, 0);
    lv_obj_set_scrollable(list, true);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_add_flag(list, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(list, on_outside_click, LV_EVENT_CLICKED, NULL);
    for (i = 0; i < 6; i++) {
        lv_obj_t *group = lv_obj_create(list);

        ui_strip(group);
        lv_obj_set_width(group, lv_pct(100));
        lv_obj_set_height(group, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(group, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(group, 6, 0);
        ui_label(group, labels[i], &ui_font_dm_11, COL_V_RUST);
        s_fields[i] = lv_textarea_create(group);
        lv_textarea_set_one_line(s_fields[i], true);
        lv_textarea_set_max_length(s_fields[i], i == 0 ? DECK_NAME_LEN - 1 :
                                   i == 1 ? DECK_CAMERA_HOST_LEN - 1 :
                                   i == 2 ? 5 : i == 3 ? DECK_CAMERA_PATH_LEN - 1 :
                                   i == 4 ? DECK_CAMERA_USER_LEN - 1 : DECK_CAMERA_PASS_LEN - 1);
        lv_textarea_set_text(s_fields[i], values[i]);
        lv_obj_set_width(s_fields[i], lv_pct(100));
        ui_style_textarea(s_fields[i]);
        if (i == 4) {
            lv_textarea_set_placeholder_text(s_fields[i], "Username");
        }
        if (i == 5) {
            lv_textarea_set_password_mode(s_fields[i], true);
            lv_textarea_set_password_bullet(s_fields[i], "•");
            lv_textarea_set_placeholder_text(s_fields[i], "••••••••");
        }
        lv_obj_add_event_cb(s_fields[i], on_focus, LV_EVENT_FOCUSED, NULL);
        lv_obj_add_event_cb(s_fields[i], on_focus, LV_EVENT_CLICKED, NULL);
    }
    /* Floating footer: anchored to the bottom, drawn on top of the scrolling fields and
       OUTSIDE the scroll area, so the buttons are always fully visible (never clipped by
       the list while scrolling) and never pushed off by flex. Opaque parchment hides any
       field scrolling underneath. */
    footer = lv_obj_create(root);
    lv_obj_add_flag(footer, LV_OBJ_FLAG_FLOATING);
    ui_strip(footer);
    lv_obj_set_width(footer, lv_pct(100));
    lv_obj_set_height(footer, LV_SIZE_CONTENT);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_flex_flow(footer, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(footer, 8, 0);
    lv_obj_set_style_pad_top(footer, 8, 0);
    /* opaque strip reaches the content bottom; inner pad keeps the buttons off the edge */
    lv_obj_set_style_pad_bottom(footer, 20, 0);
    lv_obj_set_style_bg_color(footer, ui_col(COL_V_PAPER), 0);
    lv_obj_set_style_bg_opa(footer, LV_OPA_COVER, 0);
    lv_obj_set_overflow_visible(footer, true);
    lv_obj_add_flag(footer, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(footer, on_outside_click, LV_EVENT_CLICKED, NULL);

    s_error = ui_label(footer, " ", &ui_font_dm_11, COL_V_MUTED);
    s_actions = lv_obj_create(footer);
    ui_strip(s_actions);
    lv_obj_set_width(s_actions, lv_pct(100));
    lv_obj_set_height(s_actions, 50);
    lv_obj_set_flex_flow(s_actions, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_actions, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
            LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(s_actions, 8, 0);
    lv_obj_set_overflow_visible(s_actions, true);

    test = lv_button_create(s_actions);
    ui_strip(test);
    ui_clickable(test);
    lv_obj_set_flex_grow(test, 1);
    lv_obj_set_height(test, 44);
    ui_style_parch_button(test);
    lv_obj_set_style_radius(test, 15, 0);
    lv_obj_center(ui_label(test, "Test connection", &ui_font_fredoka_13, COL_V_DEEP));
    lv_obj_add_event_cb(test, on_test, LV_EVENT_SHORT_CLICKED, NULL);
    lv_obj_add_event_cb(test, on_outside_click, LV_EVENT_CLICKED, NULL);

    save = lv_button_create(s_actions);
    ui_strip(save);
    ui_clickable(save);
    lv_obj_set_flex_grow(save, 1);
    lv_obj_set_height(save, 44);
    ui_style_coral_button(save);
    lv_obj_set_style_radius(save, 15, 0);
    lv_obj_center(ui_label(save, "Save camera", &ui_font_fredoka_13, COL_V_CREAM));
    lv_obj_add_event_cb(save, on_save, LV_EVENT_SHORT_CLICKED, NULL);
    lv_obj_add_event_cb(save, on_outside_click, LV_EVENT_CLICKED, NULL);

    s_keyboard = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(s_keyboard, 480, 200);
    lv_obj_align(s_keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    ui_style_keyboard_voyage(s_keyboard);
    lv_obj_set_hidden(s_keyboard, true);
    lv_obj_add_event_cb(s_keyboard, on_ready, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(s_keyboard, on_ready, LV_EVENT_CANCEL, NULL);
}

void scr_camera_reg(void)
{
    /* The live view polls from its own CAMERA_REFRESH_PERIOD_MS timer, so the
       shared UI tick has no work to do here (on_do left NULL). */
    static const ui_scr_ops_t ops = { .state = STATE_CAMERA, .on_entry = enter_camera,
                                      .on_do = NULL, .on_exit = exit_camera };
    static const ui_scr_ops_t setup = { .state = STATE_CAMERA_SETUP, .on_entry = enter_setup,
                                        .on_do = poll_setup, .on_exit = exit_setup };
    ui_scr_reg(&ops);
    ui_scr_reg(&setup);
}
