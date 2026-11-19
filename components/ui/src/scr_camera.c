#include "ui_scr.h"
#include "scr_camera.h"

#include "deck/deck.h"
#include "camera/camera_client.h"
#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_sleep.h"
#include "ui_theme.h"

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

static void enter_camera(lv_obj_t *root)
{
    lv_obj_t *preview;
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
    if (deck_get_obj(s_camera_id, &camera) && camera.type == DECK_TYPE_CAMERA && s_image_data) {
        name = camera.name;
        started = camera_client_start(&camera.attr.camera.config);
    }
    s_seen_revision = 0;
    ui_sleep_set_wake_lock(CAMERA_WAKE_LOCK, true);

    ui_title_bar_action(root, "LIVE VIEW", name, on_back, &ui_ico_settings,
                        on_edit);
    preview = lv_obj_create(root);
    ui_strip(preview);
    lv_obj_set_size(preview, lv_pct(100), 300);
    lv_obj_set_style_radius(preview, 24, 0);
    lv_obj_set_style_bg_color(preview, ui_col(COL_ICON_BG), 0);
    lv_obj_set_style_bg_opa(preview, LV_OPA_COVER, 0);
    s_preview_image = lv_image_create(preview);
    lv_obj_set_size(s_preview_image, lv_pct(100), lv_pct(100));
    lv_image_set_inner_align(s_preview_image, LV_IMAGE_ALIGN_CENTER);
    if (s_image_data != NULL) {
        /* Describe the frame once; poll_camera only swaps header.data. */
        memset(&s_image_desc, 0, sizeof(s_image_desc));
        s_image_desc.header.cf = LV_COLOR_FORMAT_RGB565;
        s_image_desc.header.w = CAMERA_RENDER_MAX_WIDTH;
        s_image_desc.header.h = CAMERA_RENDER_MAX_HEIGHT;
        s_image_desc.header.stride = (uint32_t)CAMERA_RENDER_MAX_WIDTH * 2u;
        s_image_desc.data = s_image_data;
        s_image_desc.data_size = CAMERA_RENDER_MAX_BYTES;
        lv_image_set_src(s_preview_image, &s_image_desc);
    }
    s_preview_label = ui_label(preview, !s_image_data ? "Camera memory unavailable" :
                               started ? "Connecting to camera..." : "Unable to start camera",
                               &ui_font_sg_22, COL_INK);
    lv_obj_center(s_preview_label);

    /* Frames refresh on their own fast timer so the shared UI tick stays slow. */
    if (s_refresh_timer == NULL) {
        s_refresh_timer = lv_timer_create(on_refresh_timer, CAMERA_REFRESH_PERIOD_MS,
                                          (void *)&s_refresh_tag);
    }
}

static void exit_camera(void)
{
    if (s_refresh_timer != NULL) {
        lv_timer_delete(s_refresh_timer);
        s_refresh_timer = NULL;
    }
    camera_client_stop();
    free(s_image_data);
    s_image_data = NULL;
    s_preview_image = NULL;
    s_preview_label = NULL;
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
    if (size && revision != s_seen_revision && width && height) {
        /* Same descriptor, new pixels: the source is already registered. */
        if (s_image_desc.data != s_image_data) {
            s_image_desc.data = s_image_data;
            lv_image_set_src(s_preview_image, &s_image_desc);
        }
        lv_obj_invalidate(s_preview_image);
        lv_obj_set_hidden(s_preview_label, true);
        s_seen_revision = revision;
#ifndef UI_SIM
        ESP_LOGI(TAG, "Displaying RGB revision %lu: %u bytes, %ux%u",
                 (unsigned long)revision, (unsigned)size,
                 (unsigned)width, (unsigned)height);
#endif
    } else if (size && revision != s_seen_revision) {
        lv_label_set_text(s_preview_label, "Invalid camera frame");
        lv_obj_set_hidden(s_preview_label, false);
        s_seen_revision = revision;
#ifndef UI_SIM
        ESP_LOGW(TAG, "Rejected RGB revision %lu (%u bytes)",
                 (unsigned long)revision, (unsigned)size);
#endif
    } else if (camera_client_status() == CAMERA_CLIENT_RETRYING) {
        lv_label_set_text(s_preview_label, "Reconnecting...");
        lv_obj_set_hidden(s_preview_label, false);
    } else if (size && !s_seen_revision && camera_client_status() == CAMERA_CLIENT_LIVE) {
        lv_label_set_text(s_preview_label, "Unsupported camera frame");
        lv_obj_set_hidden(s_preview_label, false);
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
    lv_obj_set_style_border_color(field, ui_col(on ? COL_LIME : COL_LINE), 0);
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
    ui_style_keyboard(s_keyboard);
    lv_obj_set_hidden(s_keyboard, false);
    lv_obj_move_foreground(s_keyboard);
}

static void on_ready(lv_event_t *e)
{
    unsigned i;

    (void)e;
    lv_keyboard_set_textarea(s_keyboard, NULL);
    lv_obj_set_hidden(s_keyboard, true);
    for (i = 0; i < 6; i++) {
        set_field_active(s_fields[i], false);
    }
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
        lv_label_set_text(s_error, "No camera stream; check Pi settings");
    }
}

static void exit_setup(void)
{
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

static void enter_setup(lv_obj_t *root)
{
    static const char *labels[] = {
        "CAMERA NAME", "PI IP OR HOSTNAME", "PORT", "MJPEG PATH",
        "USERNAME (OPTIONAL)", "PASSWORD (OPTIONAL)"
    };
    deck_obj_t camera;
    lv_obj_t *list;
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
    ui_title_bar_back(root, "CAMERA SETUP", s_editing ? "Edit camera" : "Add camera", on_setup_back);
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
    lv_obj_set_scrollable(list, true);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 11, 0);
    for (i = 0; i < 6; i++) {
        lv_obj_t *group = lv_obj_create(list);

        ui_strip(group);
        lv_obj_set_width(group, lv_pct(100));
        lv_obj_set_height(group, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(group, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(group, 6, 0);
        ui_label(group, labels[i], &ui_font_dm_11, COL_MUTED);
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
            lv_textarea_set_placeholder_text(s_fields[i], "MotionEye username");
        }
        if (i == 5) {
            lv_textarea_set_password_mode(s_fields[i], true);
            lv_textarea_set_password_bullet(s_fields[i], "•");
            lv_textarea_set_placeholder_text(s_fields[i], "••••••••");
        }
        lv_obj_add_event_cb(s_fields[i], on_focus, LV_EVENT_FOCUSED, NULL);
        lv_obj_add_event_cb(s_fields[i], on_focus, LV_EVENT_CLICKED, NULL);
    }
    s_error = ui_label(root, " ", &ui_font_dm_11, COL_MUTED);
    s_actions = lv_obj_create(root);
    ui_strip(s_actions);
    lv_obj_set_width(s_actions, lv_pct(100));
    lv_obj_set_height(s_actions, 44);
    lv_obj_set_flex_flow(s_actions, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_actions, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
            LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(s_actions, 8, 0);

    test = lv_button_create(s_actions);
    ui_strip(test);
    ui_clickable(test);
    lv_obj_set_flex_grow(test, 1);
    lv_obj_set_height(test, 44);
    ui_style_outline_button(test);
    lv_obj_center(ui_label(test, "Test connection", &ui_font_sg_16, COL_INK));
    lv_obj_add_event_cb(test, on_test, LV_EVENT_SHORT_CLICKED, NULL);

    save = lv_button_create(s_actions);
    ui_strip(save);
    ui_clickable(save);
    lv_obj_set_flex_grow(save, 1);
    lv_obj_set_height(save, 44);
    ui_style_primary_button(save);
    lv_obj_center(ui_label(save, "Save camera", &ui_font_sg_16, COL_LIME_INK));
    lv_obj_add_event_cb(save, on_save, LV_EVENT_SHORT_CLICKED, NULL);

    s_keyboard = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(s_keyboard, 480, 200);
    lv_obj_align(s_keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    ui_style_keyboard(s_keyboard);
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
