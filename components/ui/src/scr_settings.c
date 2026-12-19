#include "ui_scr.h"

#include "deck/deck.h"
#include "hal/hal.h"
#include "ui_priv.h"
#include "ui_theme.h"

#ifndef UI_SIM
#include "esp_timer.h"
#include "esp_system.h"
#include "esp_netif.h"
#endif

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *label;
    const char *desc;
    const char *idle_desc;
    uint8_t min;
} timeout_opt_t;

static const timeout_opt_t s_timeout_options[5] = {
    { "2 min", "Best for saving power", "Quick glanceable weather", 2 },
    { "5 min", "Short idle time", "Short unused time", 5 },
    { "10 min", "Recommended", "Recommended", 10 },
    { "30 min", "Keep controls visible", "Stay on the last screen", 30 },
    { "Never", "Display always stays on", "Do not show idle weather", 0 },
};

static deck_id_t s_id_settings;
static uint32_t s_seq;

/* Main Settings widgets */
static lv_obj_t *s_bright_lab;
static lv_obj_t *s_slider;
static lv_obj_t *s_wifi_sub;
static lv_obj_t *s_wifi_trail;
static lv_obj_t *s_sleep_sub;
static uint32_t s_bright_preview_tick;
static uint8_t s_bright_preview_pct;

/* Wi-Fi Sub-Screen widgets */
static lv_obj_t *s_wifi_cur_state;
static lv_obj_t *s_wifi_cur_ssid;
static lv_obj_t *s_wifi_cur_dot;
static lv_obj_t *s_wifi_pass_ta;
static lv_obj_t *s_wifi_cur_card;
static lv_obj_t *s_wifi_sec_label;
static lv_obj_t *s_wifi_scan_btn;
static lv_obj_t *s_wifi_list;
static lv_obj_t *s_wifi_sheet;
static lv_obj_t *s_wifi_setup;
static lv_obj_t *s_wifi_kb;
static uint8_t s_wifi_scan_ticks;
static char s_wifi_setup_ssid[DECK_SSID_LEN];
static char s_wifi_sheet_ssid[DECK_SSID_LEN];

/* Sleep Sub-Screen widgets */
static lv_obj_t *s_sleep_hero_val;
static lv_obj_t *s_sleep_opt_val;
static lv_obj_t *s_idle_opt_val;
static bool s_timeout_idle;
static lv_obj_t *s_night_track;
static lv_obj_t *s_night_knob;

/* Sleep Timeout Sub-Screen widgets */
static lv_obj_t *s_timeout_rows[5];
static lv_obj_t *s_timeout_radios[5];
static lv_obj_t *s_timeout_checks[5];

/* Info Sub-Screen widgets */
static lv_obj_t *s_info_wifi;
static lv_obj_t *s_info_ip;
static lv_obj_t *s_info_up;
static lv_obj_t *s_info_free;

static void poll_settings(void);
static void poll_wifi(void);
static void poll_sleep(void);
static void poll_sleep_timeout(void);
static void poll_info(void);
static void hide_wifi_keyboard(void);

static void on_back_settings(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_SETTINGS);
}

static void on_open_sub(lv_event_t *e)
{
    sm_event_t ev = (sm_event_t)(uintptr_t)lv_event_get_user_data(e);
    ui_sm_post(ev);
}

static void fmt_sleep(char *buf, size_t n, uint8_t min, bool row_fmt)
{
    if (min == 0) {
        snprintf(buf, n, "%s", row_fmt ? "Never sleeps" : "Never");
    } else {
        snprintf(buf, n, "After %u min", min);
    }
}

static const char *rssi_label(int8_t rssi)
{
    if (rssi >= -55) {
        return "Strong";
    }
    if (rssi >= -70) {
        return "Good";
    }
    return "Fair";
}

static lv_obj_t *make_sub_col(lv_obj_t *root)
{
    lv_obj_t *col = lv_obj_create(root);

    ui_strip(col);
    lv_obj_set_width(col, lv_pct(100));
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 9, 0);
    lv_obj_set_style_pad_top(col, 12, 0);
    lv_obj_set_style_pad_bottom(col, 14, 0);
    /* let a tall screen (e.g. Panel info) scroll vertically; horizontal drags still bubble
       up to the swipe-back gesture */
    lv_obj_set_scrollable(col, true);
    lv_obj_set_scroll_dir(col, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(col, LV_SCROLLBAR_MODE_ACTIVE);
    /* make the column itself clickable so a drag anywhere on it (its non-clickable cards let
       the press fall through) starts the scroll, not only a drag that begins on a button */
    lv_obj_add_flag(col, LV_OBJ_FLAG_CLICKABLE);
    return col;
}

static lv_obj_t *make_symbol_box(lv_obj_t *parent, const lv_image_dsc_t *src,
                                 int32_t box_sz, int32_t radius, int32_t ico_sz)
{
    lv_obj_t *icon = lv_obj_create(parent);

    (void)radius;
    ui_strip(icon);
    lv_obj_set_size(icon, box_sz, box_sz);
    ui_style_brass_medal(icon);
    lv_obj_set_style_radius(icon, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_margin_right(icon, 12, 0);
    ui_icon(icon, src, ico_sz, COL_V_CREAM);
    lv_obj_center(lv_obj_get_child(icon, 0));
    return icon;
}

/* Parchment screen background + faint grid for every voyage settings screen (figma paper),
   and its teardown so the grid does not bleed onto the next screen (e.g. Home). */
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

static lv_obj_t *make_hero_card(lv_obj_t *parent, int32_t h)
{
    lv_obj_t *card = lv_obj_create(parent);

    ui_strip(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, h);
    lv_obj_set_style_pad_hor(card, 15, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_style_plank(card);
    return card;
}

/* ---------------- Main Settings Screen ---------------- */

static void on_bright(lv_event_t *e)
{
    int32_t v = lv_slider_get_value(lv_event_get_target_obj(e));
    char buf[8];

    snprintf(buf, sizeof(buf), "%ld%%", (long)v);
    lv_label_set_text(s_bright_lab, buf);
    if ((uint8_t)v != s_bright_preview_pct &&
        lv_tick_elaps(s_bright_preview_tick) >= 50) {
        hw_backlight_set((uint8_t)v);
        s_bright_preview_pct = (uint8_t)v;
        s_bright_preview_tick = lv_tick_get();
    }
}

static void on_bright_release(lv_event_t *e)
{
    int32_t v = lv_slider_get_value(lv_event_get_target_obj(e));
    deck_act_arg_t arg = { .u8 = (uint8_t)v };

    (void)deck_action(s_id_settings, DECK_ACT_SET_BACKLIGHT, &arg);
    poll_settings();
}

static lv_obj_t *setting_row(lv_obj_t *list, const lv_image_dsc_t *src, const char *title,
                             const char *sub, const char *trail, sm_event_t open_ev,
                             lv_obj_t **sub_out, lv_obj_t **trail_out)
{
    lv_obj_t *row = lv_button_create(list);
    lv_obj_t *txt;

    ui_strip(row);
    ui_clickable(row);
    ui_style_plank(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 70);
    lv_obj_set_style_pad_hor(row, 15, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(row, on_open_sub, LV_EVENT_SHORT_CLICKED, (void *)(uintptr_t)open_ev);

    (void)make_symbol_box(row, src, 42, 14, 24);

    txt = lv_obj_create(row);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, title, &ui_font_fredoka_16, COL_V_DEEP);
    {
        lv_obj_t *s = ui_label(txt, sub, &ui_font_dm_14, COL_V_MUTED);
        if (sub_out != NULL) {
            *sub_out = s;
        }
    }
    if (trail != NULL) {
        lv_obj_t *t = ui_label(row, trail, &ui_font_dm_11, COL_V_CORAL);
        lv_obj_set_style_margin_right(t, 6, 0);
        if (trail_out != NULL) {
            *trail_out = t;
        }
    }
    ui_icon(row, &ui_ico_chevron, 20, COL_V_MUTED);
    return row;
}

static void make_brightness_card(lv_obj_t *list, uint8_t init_bl)
{
    lv_obj_t *range = lv_obj_create(list);
    lv_obj_t *head;
    lv_obj_t *txt;

    ui_strip(range);
    ui_style_plank(range);
    lv_obj_set_width(range, lv_pct(100));
    lv_obj_set_height(range, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(range, 16, 0);
    lv_obj_set_flex_flow(range, LV_FLEX_FLOW_COLUMN);

    head = lv_obj_create(range);
    ui_strip(head);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_set_height(head, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    (void)make_symbol_box(head, &ui_ico_lantern, 42, 14, 24);

    txt = lv_obj_create(head);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "Brightness", &ui_font_fredoka_16, COL_V_DEEP);
    ui_label(txt, "Display intensity", &ui_font_dm_14, COL_V_MUTED);
    s_bright_lab = ui_label(head, "80%", &ui_font_fredoka_16, COL_V_CORAL);

    s_slider = lv_slider_create(range);
    lv_obj_set_width(s_slider, lv_pct(100));
    lv_obj_set_style_margin_top(s_slider, 16, 0);
    lv_slider_set_range(s_slider, 20, 100);
    lv_slider_set_value(s_slider, (int32_t)init_bl, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_slider, ui_col(0xD8C7A0), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_slider, ui_col(COL_V_CORAL), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_slider, ui_col(COL_V_BRASS_HI), LV_PART_KNOB);
    lv_obj_set_style_border_width(s_slider, 4, LV_PART_KNOB);
    lv_obj_set_style_border_color(s_slider, ui_col(COL_V_CORAL), LV_PART_KNOB);
    lv_obj_add_event_cb(s_slider, on_bright, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(s_slider, on_bright_release, LV_EVENT_RELEASED, NULL);
    s_bright_preview_pct = init_bl;
    s_bright_preview_tick = lv_tick_get();
}

static void enter_settings(lv_obj_t *root)
{
    lv_obj_t *list;
    deck_obj_t set;
    bool ok;
    char sleep_buf[24];

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    ok = deck_get_obj(s_id_settings, &set);
    fmt_sleep(sleep_buf, sizeof(sleep_buf), ok ? set.attr.settings.sleep.min : 10, true);

    voyage_bg(root);
    ui_title_bar_voyage(root, "ENGINE ROOM", "Settings", NULL, NULL, NULL);

    list = lv_obj_create(root);
    ui_strip(list);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_flex_grow(list, 1);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 10, 0);
    lv_obj_set_style_pad_top(list, 12, 0);

    make_brightness_card(list, ok ? set.attr.settings.display.backlight_pct : 80);
    setting_row(list, &ui_ico_wifi, "Wi-Fi", ok ? set.attr.settings.wifi.ssid : "",
                (ok && set.attr.settings.wifi.on) ? "CONNECTED" : "SETUP",
                EVENT_OPEN_WIFI, &s_wifi_sub, &s_wifi_trail);
    setting_row(list, &ui_ico_moon, "Sleep display", sleep_buf, NULL,
                EVENT_OPEN_SLEEP, &s_sleep_sub, NULL);
    setting_row(list, &ui_ico_scroll, "Panel info", "ESP32-S3 - v1.0", NULL,
                EVENT_OPEN_INFO, NULL, NULL);

    s_seq = 0;
    poll_settings();
}

static void poll_settings(void)
{
    deck_obj_t set;
    char buf[24];

    if (s_bright_lab == NULL || !deck_get_obj(s_id_settings, &set) || set.seq == s_seq) {
        return;
    }
    s_seq = set.seq;
    snprintf(buf, sizeof(buf), "%u%%", set.attr.settings.display.backlight_pct);
    lv_label_set_text(s_bright_lab, buf);
    if (s_wifi_sub != NULL) {
        lv_label_set_text(s_wifi_sub, set.attr.settings.wifi.ssid);
    }
    if (s_wifi_trail != NULL) {
        lv_label_set_text(s_wifi_trail,
            set.attr.settings.wifi.state == DECK_WIFI_STATE_CONNECTED ? "CONNECTED" : "SETUP");
    }
    if (s_sleep_sub != NULL) {
        fmt_sleep(buf, sizeof(buf), set.attr.settings.sleep.min, true);
        lv_label_set_text(s_sleep_sub, buf);
    }
    if (lv_slider_is_dragged(s_slider) == false) {
        lv_slider_set_value(s_slider, (int32_t)set.attr.settings.display.backlight_pct, LV_ANIM_OFF);
    }
}

static void exit_settings(void)
{
    voyage_bg_exit();
    s_bright_lab = NULL;
    s_slider = NULL;
    s_wifi_sub = NULL;
    s_wifi_trail = NULL;
    s_sleep_sub = NULL;
    s_bright_preview_tick = 0;
}

/* ---------------- Wi-Fi Sub-Screen ---------------- */

static void apply_wifi_dot(deck_wifi_state_t state)
{
    if (s_wifi_cur_dot == NULL) {
        return;
    }
    switch (state) {
    case DECK_WIFI_STATE_CONNECTED:
        lv_obj_set_style_bg_color(s_wifi_cur_dot, ui_col(COL_V_GREEN), 0);
        lv_obj_set_style_shadow_width(s_wifi_cur_dot, 8, 0);
        lv_obj_set_style_shadow_color(s_wifi_cur_dot, ui_col(COL_V_GREEN), 0);
        lv_obj_set_style_shadow_opa(s_wifi_cur_dot, LV_OPA_40, 0);
        break;
    case DECK_WIFI_STATE_CONNECTING:
        lv_obj_set_style_bg_color(s_wifi_cur_dot, ui_col(0xE6B800), 0);
        lv_obj_set_style_shadow_width(s_wifi_cur_dot, 4, 0);
        lv_obj_set_style_shadow_color(s_wifi_cur_dot, ui_col(0xE6B800), 0);
        lv_obj_set_style_shadow_opa(s_wifi_cur_dot, LV_OPA_40, 0);
        break;
    case DECK_WIFI_STATE_AUTH_FAIL:
    case DECK_WIFI_STATE_FAIL:
        lv_obj_set_style_bg_color(s_wifi_cur_dot, ui_col(0xFF5C5C), 0);
        lv_obj_set_style_shadow_width(s_wifi_cur_dot, 4, 0);
        lv_obj_set_style_shadow_color(s_wifi_cur_dot, ui_col(0xFF5C5C), 0);
        lv_obj_set_style_shadow_opa(s_wifi_cur_dot, LV_OPA_40, 0);
        break;
    case DECK_WIFI_STATE_DISCONNECTED:
    default:
        lv_obj_set_style_bg_color(s_wifi_cur_dot, ui_col(0xC9B78F), 0);
        lv_obj_set_style_shadow_width(s_wifi_cur_dot, 0, 0);
        break;
    }
}

static void apply_wifi_status_labels(const deck_settings_wifi_t *w)
{
    const char *state_txt = "NOT CONNECTED";
    const char *ssid_txt = "Choose a network";

    switch (w->state) {
    case DECK_WIFI_STATE_CONNECTED:
        state_txt = "CONNECTED TO";
        ssid_txt = w->ssid;
        break;
    case DECK_WIFI_STATE_CONNECTING:
        state_txt = "CONNECTING...";
        ssid_txt = w->ssid;
        break;
    case DECK_WIFI_STATE_AUTH_FAIL:
        state_txt = "INCORRECT PASSWORD";
        ssid_txt = w->ssid;
        break;
    case DECK_WIFI_STATE_FAIL:
        state_txt = "CONNECTION FAILED";
        ssid_txt = w->ssid;
        break;
    default:
        if (w->ssid[0] != '\0') {
            ssid_txt = w->ssid;
        }
        break;
    }
    if (s_wifi_cur_state != NULL) {
        lv_label_set_text(s_wifi_cur_state, state_txt);
    }
    if (s_wifi_cur_ssid != NULL) {
        lv_label_set_text(s_wifi_cur_ssid, ssid_txt);
    }
}

static void close_wifi_setup(void)
{
    if (s_wifi_setup != NULL) {
        lv_obj_delete(s_wifi_setup);
        s_wifi_setup = NULL;
    }
    s_wifi_setup_ssid[0] = '\0';
}

static void hide_wifi_sheet(void)
{
    hide_wifi_keyboard();
    if (s_wifi_sheet != NULL) {
        lv_obj_set_hidden(s_wifi_sheet, true);
    }
    s_wifi_sheet_ssid[0] = '\0';
}

static void do_connect_wifi(const char *pass)
{
    deck_act_arg_t arg = {0};

    if (s_wifi_sheet_ssid[0] != '\0') {
        arg.s = s_wifi_sheet_ssid;
        (void)deck_action(s_id_settings, DECK_ACT_SELECT_WIFI, &arg);
    }
    arg.s = (pass != NULL) ? pass : "";
    (void)deck_action(s_id_settings, DECK_ACT_CONNECT_WIFI, &arg);
    hide_wifi_sheet();
    poll_wifi();
}

static void set_wifi_typing(bool typing)
{
    if (s_wifi_cur_card != NULL) {
        lv_obj_set_hidden(s_wifi_cur_card, typing);
    }
    if (s_wifi_sec_label != NULL) {
        lv_obj_set_hidden(s_wifi_sec_label, typing);
    }
    if (s_wifi_scan_btn != NULL) {
        lv_obj_set_hidden(s_wifi_scan_btn, typing);
    }
    if (s_wifi_list != NULL) {
        lv_obj_set_hidden(s_wifi_list, typing);
    }
    if (s_wifi_pass_ta != NULL) {
        lv_obj_set_style_border_color(s_wifi_pass_ta,
                                      ui_col(typing ? COL_V_CORAL : COL_V_ROPE), 0);
        lv_obj_set_style_border_opa(s_wifi_pass_ta, typing ? (lv_opa_t)140 : LV_OPA_COVER, 0);
    }
}

static void hide_wifi_keyboard(void)
{
    if (s_wifi_kb == NULL) {
        return;
    }
    lv_obj_set_hidden(s_wifi_kb, true);
    if (s_wifi_pass_ta != NULL) {
        lv_obj_remove_state(s_wifi_pass_ta, LV_STATE_FOCUSED);
    }
    set_wifi_typing(false);
}

static void show_wifi_keyboard(void)
{
    if (s_wifi_kb == NULL || s_wifi_pass_ta == NULL) {
        return;
    }
    lv_keyboard_set_textarea(s_wifi_kb, s_wifi_pass_ta);
    lv_obj_add_state(s_wifi_pass_ta, LV_STATE_FOCUSED);
    lv_obj_set_hidden(s_wifi_kb, false);
    set_wifi_typing(true);
}

static void on_pass_click(lv_event_t *e)
{
    (void)e;
    show_wifi_keyboard();
}

static void on_sheet_cancel(lv_event_t *e)
{
    (void)e;
    hide_wifi_sheet();
}

static void on_sheet_connect(lv_event_t *e)
{
    const char *pw;

    (void)e;
    pw = s_wifi_pass_ta != NULL ? lv_textarea_get_text(s_wifi_pass_ta) : "";
    if (pw == NULL || pw[0] == '\0') {
        return;
    }
    do_connect_wifi(pw);
}

static void on_kb_ready(lv_event_t *e)
{
    (void)e;
    on_sheet_connect(e);
}

static void on_kb_cancel(lv_event_t *e)
{
    (void)e;
    hide_wifi_sheet();
}

static void make_wifi_keyboard(void)
{
    s_wifi_kb = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(s_wifi_kb, 480, 200);
    lv_obj_align(s_wifi_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    ui_style_keyboard_voyage(s_wifi_kb);
    lv_obj_add_event_cb(s_wifi_kb, on_kb_ready, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(s_wifi_kb, on_kb_cancel, LV_EVENT_CANCEL, NULL);
    lv_obj_set_hidden(s_wifi_kb, true);
}

static void show_wifi_sheet(const char *ssid)
{
    char lab[48];

    strncpy(s_wifi_sheet_ssid, ssid, sizeof(s_wifi_sheet_ssid) - 1);
    s_wifi_sheet_ssid[sizeof(s_wifi_sheet_ssid) - 1] = '\0';
    if (s_wifi_sheet == NULL || s_wifi_pass_ta == NULL) {
        return;
    }
    snprintf(lab, sizeof(lab), "Password for %s", ssid);
    lv_label_set_text(lv_obj_get_child(s_wifi_sheet, 0), lab);
    lv_textarea_set_text(s_wifi_pass_ta, "");
    lv_obj_set_hidden(s_wifi_sheet, false);
    show_wifi_keyboard();
}

static void make_wifi_current_card(lv_obj_t *col)
{
    lv_obj_t *cur = make_hero_card(col, 64);
    lv_obj_t *txt;

    s_wifi_cur_card = cur;
    (void)make_symbol_box(cur, &ui_ico_wifi, 42, 14, 24);
    txt = lv_obj_create(cur);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    s_wifi_cur_state = ui_label(txt, "CONNECTED TO", &ui_font_dm_11, COL_V_MUTED);
    s_wifi_cur_ssid = ui_label(txt, "Desk Network", &ui_font_fredoka_16, COL_V_DEEP);

    s_wifi_cur_dot = lv_obj_create(cur);
    ui_strip(s_wifi_cur_dot);
    lv_obj_set_size(s_wifi_cur_dot, 9, 9);
    lv_obj_set_style_radius(s_wifi_cur_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_wifi_cur_dot, LV_OPA_COVER, 0);
}

static void paint_scan_btn(void)
{
    lv_obj_t *lab;
    bool busy = (s_wifi_scan_ticks > 0);

    if (s_wifi_scan_btn == NULL) {
        return;
    }
    lab = lv_obj_get_child(s_wifi_scan_btn, 0);
    if (lab != NULL) {
        lv_label_set_text(lab, busy ? "Scanning..." : "Scan");
        lv_obj_set_style_text_color(lab, ui_col(busy ? COL_V_MUTED : COL_V_DEEP), 0);
    }
    if (busy) {
        lv_obj_add_state(s_wifi_scan_btn, LV_STATE_DISABLED);
        lv_obj_set_clickable(s_wifi_scan_btn, false);
    } else {
        lv_obj_remove_state(s_wifi_scan_btn, LV_STATE_DISABLED);
        lv_obj_set_clickable(s_wifi_scan_btn, true);
    }
}

static void on_wifi_scan(lv_event_t *e)
{
    (void)e;
    if (s_wifi_scan_ticks > 0) {
        return;
    }
    hide_wifi_sheet();
    close_wifi_setup();
    (void)deck_action(s_id_settings, DECK_ACT_SCAN_WIFI, NULL);
    s_wifi_scan_ticks = 10;
    s_seq = 0;
    paint_scan_btn();
    poll_wifi();
}

static void join_wifi_ap(uint8_t idx)
{
    deck_obj_t set;
    deck_act_arg_t arg = {0};
    const deck_wifi_ap_t *ap;

    if (!deck_get_obj(s_id_settings, &set) || idx >= set.attr.settings.wifi.ap_count) {
        return;
    }
    ap = &set.attr.settings.wifi.aps[idx];
    if (deck_wifi_login_known(ap->ssid) || ap->open) {
        arg.s = ap->ssid;
        (void)deck_action(s_id_settings, DECK_ACT_SELECT_WIFI, &arg);
        do_connect_wifi("");
        return;
    }
    show_wifi_sheet(ap->ssid);
}

static void on_wifi_ap_click(lv_event_t *e)
{
    uint8_t idx = (uint8_t)((uintptr_t)lv_event_get_user_data(e) - 1u);

    join_wifi_ap(idx);
}

static void on_wifi_setup_scrim(lv_event_t *e)
{
    (void)e;
    close_wifi_setup();
}

static void on_wifi_setup_close(lv_event_t *e)
{
    lv_event_stop_bubbling(e);
    close_wifi_setup();
}

static void on_wifi_forget(lv_event_t *e)
{
    deck_act_arg_t arg = {0};

    lv_event_stop_bubbling(e);
    arg.s = s_wifi_setup_ssid;
    (void)deck_action(s_id_settings, DECK_ACT_FORGET_WIFI, &arg);
    close_wifi_setup();
    s_seq = 0;
    poll_wifi();
}

static void open_wifi_setup(const char *ssid)
{
    lv_obj_t *scrim;
    lv_obj_t *card;
    lv_obj_t *close_btn;
    lv_obj_t *ico_box;
    lv_obj_t *forget;
    deck_obj_t set;
    bool can_forget;

    close_wifi_setup();
    strncpy(s_wifi_setup_ssid, ssid, sizeof(s_wifi_setup_ssid) - 1);
    s_wifi_setup_ssid[sizeof(s_wifi_setup_ssid) - 1] = '\0';
    can_forget = deck_wifi_login_known(ssid);
    if (deck_get_obj(s_id_settings, &set) &&
            set.attr.settings.wifi.state == DECK_WIFI_STATE_CONNECTED &&
            strncmp(set.attr.settings.wifi.ssid, ssid, DECK_SSID_LEN) == 0) {
        can_forget = true;
    }

    scrim = lv_obj_create(lv_layer_top());
    ui_strip(scrim);
    lv_obj_set_clickable(scrim, true);
    lv_obj_set_size(scrim, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(scrim, ui_col(0x0E3550), 0);
    lv_obj_set_style_bg_opa(scrim, (lv_opa_t)184, 0);
    lv_obj_add_event_cb(scrim, on_wifi_setup_scrim, LV_EVENT_CLICKED, NULL);
    s_wifi_setup = scrim;

    card = lv_obj_create(scrim);
    ui_strip(card);
    lv_obj_set_clickable(card, true);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_style_max_width(card, 340, 0);
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(card, 16, 0);
    lv_obj_set_style_pad_top(card, 20, 0);
    lv_obj_set_style_bg_color(card, ui_col(COL_V_PARCH), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_border_color(card, ui_col(COL_V_ROPE), 0);
    lv_obj_set_style_radius(card, 22, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, 6, 0);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
            LV_FLEX_ALIGN_CENTER);
    lv_obj_center(card);

    close_btn = lv_button_create(card);
    ui_strip(close_btn);
    ui_clickable(close_btn);
    lv_obj_set_size(close_btn, 32, 32);
    lv_obj_set_style_radius(close_btn, 10, 0);
    lv_obj_set_style_bg_color(close_btn, ui_col(COL_V_PARCH), 0);
    lv_obj_set_style_bg_opa(close_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(close_btn, 1, 0);
    lv_obj_set_style_border_color(close_btn, ui_col(COL_V_ROPE), 0);
    lv_obj_add_flag(close_btn, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(close_btn, LV_ALIGN_TOP_RIGHT, -12, -8);
    lv_obj_center(ui_label(close_btn, "x", &ui_font_dm_14, COL_V_MUTED));
    lv_obj_add_event_cb(close_btn, on_wifi_setup_close, LV_EVENT_CLICKED, NULL);

    ico_box = lv_obj_create(card);
    ui_strip(ico_box);
    lv_obj_set_size(ico_box, 46, 46);
    lv_obj_set_style_radius(ico_box, 15, 0);
    lv_obj_set_style_bg_color(ico_box, ui_col(COL_V_NAVY), 0);
    lv_obj_set_style_bg_opa(ico_box, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_bottom(ico_box, 5, 0);
    ui_icon(ico_box, &ui_ico_wifi, 22, COL_V_CORAL);
    lv_obj_center(lv_obj_get_child(ico_box, 0));

    ui_label(card, ssid, &ui_font_fredoka_16, COL_V_DEEP);
    ui_label(card, "Network setup", &ui_font_dm_11, COL_V_MUTED);

    if (can_forget) {
        forget = lv_button_create(card);
        ui_strip(forget);
        ui_clickable(forget);
        lv_obj_set_width(forget, lv_pct(100));
        lv_obj_set_height(forget, 48);
        lv_obj_set_style_margin_top(forget, 10, 0);
        lv_obj_set_style_pad_top(forget, 12, 0);
        lv_obj_set_style_border_width(forget, 1, 0);
        lv_obj_set_style_border_side(forget, LV_BORDER_SIDE_TOP, 0);
        lv_obj_set_style_border_color(forget, ui_col(COL_V_ROPE), 0);
        lv_obj_set_style_bg_opa(forget, LV_OPA_TRANSP, 0);
        lv_obj_center(ui_label(forget, "Forget", &ui_font_dm_14, COL_V_MUTED));
        lv_obj_add_event_cb(forget, on_wifi_forget, LV_EVENT_SHORT_CLICKED, NULL);
    }
}

static void on_wifi_ap_long(lv_event_t *e)
{
    uint8_t idx = (uint8_t)((uintptr_t)lv_event_get_user_data(e) - 1u);
    deck_obj_t set;

    if (!deck_get_obj(s_id_settings, &set) || idx >= set.attr.settings.wifi.ap_count) {
        return;
    }
    hide_wifi_sheet();
    open_wifi_setup(set.attr.settings.wifi.aps[idx].ssid);
}

static void paint_wifi_list(const deck_settings_wifi_t *w)
{
    uint8_t i;

    if (s_wifi_list == NULL) {
        return;
    }
    lv_obj_clean(s_wifi_list);
    for (i = 0; i < w->ap_count; i++) {
        lv_obj_t *row = lv_button_create(s_wifi_list);
        lv_obj_t *txt;
        char meta[40];
        bool saved = deck_wifi_login_known(w->aps[i].ssid);
        bool current = (w->state == DECK_WIFI_STATE_CONNECTED &&
                strncmp(w->aps[i].ssid, w->ssid, DECK_SSID_LEN) == 0);
        const char *kind = saved ? "Saved" : (w->aps[i].open ? "Open" : "Secured");

        ui_strip(row);
        ui_clickable(row);
        ui_style_plank(row);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_height(row, 52);
        lv_obj_set_style_radius(row, 17, 0);
        lv_obj_set_style_pad_hor(row, 12, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(row, 11, 0);
        if (current) {
            lv_obj_set_style_border_color(row, ui_col(COL_V_NAVY), 0);
            lv_obj_set_style_bg_color(row, ui_col(0xDBE8E1), 0);
        }
        ui_icon(row, &ui_ico_wifi, 22, COL_V_CORAL);
        txt = lv_obj_create(row);
        ui_strip(txt);
        lv_obj_set_flex_grow(txt, 1);
        lv_obj_set_height(txt, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(txt, 3, 0);
        ui_label(txt, w->aps[i].ssid, &ui_font_fredoka_16, COL_V_DEEP);
        snprintf(meta, sizeof(meta), "%s signal - %s", rssi_label(w->aps[i].rssi), kind);
        ui_label(txt, meta, &ui_font_dm_11, COL_V_MUTED);
        ui_icon(row, saved || w->aps[i].open ? &ui_ico_check : &ui_ico_chevron, 18, COL_V_MUTED);
        lv_obj_add_event_cb(row, on_wifi_ap_click, LV_EVENT_SHORT_CLICKED,
                            (void *)(uintptr_t)(i + 1u));
        lv_obj_add_event_cb(row, on_wifi_ap_long, LV_EVENT_LONG_PRESSED,
                            (void *)(uintptr_t)(i + 1u));
    }
}

static void make_wifi_sheet(lv_obj_t *col)
{
    lv_obj_t *actions;
    lv_obj_t *cancel;
    lv_obj_t *connect;
    lv_obj_t *lab;

    s_wifi_sheet = lv_obj_create(col);
    ui_strip(s_wifi_sheet);
    lv_obj_set_width(s_wifi_sheet, lv_pct(100));
    lv_obj_set_height(s_wifi_sheet, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(s_wifi_sheet, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(s_wifi_sheet, 9, 0);

    lab = ui_label(s_wifi_sheet, "Password", &ui_font_dm_11, COL_V_MUTED);
    lv_obj_set_style_text_font(lab, &ui_font_dm_11, 0);

    s_wifi_pass_ta = lv_textarea_create(s_wifi_sheet);
    lv_obj_set_width(s_wifi_pass_ta, lv_pct(100));
    lv_textarea_set_one_line(s_wifi_pass_ta, true);
    lv_textarea_set_password_mode(s_wifi_pass_ta, true);
    lv_textarea_set_placeholder_text(s_wifi_pass_ta, "Enter network password");
    lv_textarea_set_password_bullet(s_wifi_pass_ta, "•");
    ui_style_textarea(s_wifi_pass_ta);
    lv_obj_add_event_cb(s_wifi_pass_ta, on_pass_click, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(s_wifi_pass_ta, on_pass_click, LV_EVENT_FOCUSED, NULL);

    actions = lv_obj_create(s_wifi_sheet);
    ui_strip(actions);
    lv_obj_set_width(actions, lv_pct(100));
    lv_obj_set_height(actions, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(actions, 8, 0);

    cancel = lv_button_create(actions);
    ui_strip(cancel);
    ui_clickable(cancel);
    lv_obj_set_flex_grow(cancel, 1);
    lv_obj_set_height(cancel, 44);
    ui_style_parch_button(cancel);
    lv_obj_center(ui_label(cancel, "Cancel", &ui_font_dm_14, COL_V_DEEP));
    lv_obj_add_event_cb(cancel, on_sheet_cancel, LV_EVENT_SHORT_CLICKED, NULL);

    connect = lv_button_create(actions);
    ui_strip(connect);
    ui_clickable(connect);
    lv_obj_set_flex_grow(connect, 1);
    lv_obj_set_height(connect, 44);
    ui_style_coral_button(connect);
    lv_obj_center(ui_label(connect, "Connect", &ui_font_dm_14, COL_V_CREAM));
    lv_obj_add_event_cb(connect, on_sheet_connect, LV_EVENT_SHORT_CLICKED, NULL);

    lv_obj_set_hidden(s_wifi_sheet, true);
}

static void enter_wifi(lv_obj_t *root)
{
    lv_obj_t *col;

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    (void)deck_action(s_id_settings, DECK_ACT_SCAN_WIFI, NULL);
    voyage_bg(root);
    ui_title_bar_voyage(root, "SIGNAL MAST", "Wi-Fi", on_back_settings, NULL, NULL);
    col = make_sub_col(root);
    lv_obj_set_style_pad_row(col, 7, 0);

    make_wifi_current_card(col);
    s_wifi_sec_label = ui_label(col, "IN RANGE", &ui_font_dm_11, COL_V_MUTED);

    s_wifi_scan_btn = lv_button_create(col);
    ui_strip(s_wifi_scan_btn);
    ui_clickable(s_wifi_scan_btn);
    lv_obj_set_width(s_wifi_scan_btn, lv_pct(100));
    lv_obj_set_height(s_wifi_scan_btn, 36);
    ui_style_parch_button(s_wifi_scan_btn);
    lv_obj_center(ui_label(s_wifi_scan_btn, "Scan", &ui_font_dm_14, COL_V_DEEP));
    lv_obj_add_event_cb(s_wifi_scan_btn, on_wifi_scan, LV_EVENT_SHORT_CLICKED, NULL);

    s_wifi_list = lv_obj_create(col);
    ui_strip(s_wifi_list);
    lv_obj_set_width(s_wifi_list, lv_pct(100));
    lv_obj_set_flex_grow(s_wifi_list, 1);
    lv_obj_set_flex_flow(s_wifi_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(s_wifi_list, 6, 0);
    lv_obj_set_scrollable(s_wifi_list, true);
    lv_obj_set_scrollbar_mode(s_wifi_list, LV_SCROLLBAR_MODE_OFF);

    make_wifi_sheet(col);
    make_wifi_keyboard();

    s_wifi_scan_ticks = 10;
    s_seq = 0;
    paint_scan_btn();
    poll_wifi();
}

static void poll_wifi(void)
{
    deck_obj_t set;

    if (s_wifi_scan_ticks > 0) {
        s_wifi_scan_ticks--;
        (void)deck_action(s_id_settings, DECK_ACT_SCAN_WIFI, NULL);
        s_seq = 0;
        paint_scan_btn();
    }
    if (s_wifi_cur_ssid == NULL || !deck_get_obj(s_id_settings, &set)) {
        return;
    }
    if (set.seq == s_seq && s_wifi_list != NULL && lv_obj_get_child_count(s_wifi_list) > 0) {
        return;
    }
    s_seq = set.seq;
    apply_wifi_status_labels(&set.attr.settings.wifi);
    apply_wifi_dot(set.attr.settings.wifi.state);
    paint_wifi_list(&set.attr.settings.wifi);
}

static void exit_wifi(void)
{
    voyage_bg_exit();
    close_wifi_setup();
    if (s_wifi_kb != NULL) {
        lv_obj_delete(s_wifi_kb);
        s_wifi_kb = NULL;
    }
    s_wifi_cur_card = NULL;
    s_wifi_sec_label = NULL;
    s_wifi_cur_state = NULL;
    s_wifi_cur_ssid = NULL;
    s_wifi_cur_dot = NULL;
    s_wifi_scan_btn = NULL;
    s_wifi_list = NULL;
    s_wifi_sheet = NULL;
    s_wifi_pass_ta = NULL;
    s_wifi_scan_ticks = 0;
}

/* ---------------- Sleep Display Sub-Screen ---------------- */

static void on_toggle_night(lv_event_t *e)
{
    (void)e;
    (void)deck_action(s_id_settings, DECK_ACT_TOGGLE_NIGHT_DIM, NULL);
    poll_sleep();
}

static void paint_toggle_night(bool nd)
{
    if (s_night_track == NULL || s_night_knob == NULL) {
        return;
    }
    ui_style_voyage_switch(s_night_track, s_night_knob, nd);
}

static void on_open_timeout_scr(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_SLEEP_TIMEOUT);
}

static void on_open_idle_timeout(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_IDLE_TIMEOUT);
}

static lv_obj_t *make_sleep_timeout_row(lv_obj_t *col)
{
    lv_obj_t *btn = lv_button_create(col);
    lv_obj_t *txt;

    ui_strip(btn);
    ui_clickable(btn);
    ui_style_plank(btn);
    lv_obj_set_width(btn, lv_pct(100));
    lv_obj_set_height(btn, 62);
    lv_obj_set_style_radius(btn, 19, 0);
    lv_obj_set_style_pad_hor(btn, 15, 0);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(btn, on_open_timeout_scr, LV_EVENT_SHORT_CLICKED, NULL);

    txt = lv_obj_create(btn);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "Screen timeout", &ui_font_fredoka_16, COL_V_DEEP);
    ui_label(txt, "Choose when the display sleeps", &ui_font_dm_11, COL_V_MUTED);

    s_sleep_opt_val = ui_label(btn, "10 min", &ui_font_fredoka_16, COL_V_CORAL);
    lv_obj_set_style_margin_right(s_sleep_opt_val, 8, 0);
    ui_icon(btn, &ui_ico_chevron, 20, COL_V_MUTED);
    return btn;
}

static lv_obj_t *make_idle_timeout_row(lv_obj_t *col)
{
    lv_obj_t *btn = lv_button_create(col);
    lv_obj_t *txt;

    ui_strip(btn);
    ui_clickable(btn);
    ui_style_plank(btn);
    lv_obj_set_width(btn, lv_pct(100));
    lv_obj_set_height(btn, 62);
    lv_obj_set_style_radius(btn, 19, 0);
    lv_obj_set_style_pad_hor(btn, 15, 0);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(btn, on_open_idle_timeout, LV_EVENT_SHORT_CLICKED, NULL);

    txt = lv_obj_create(btn);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "Idle timeout", &ui_font_fredoka_16, COL_V_DEEP);
    ui_label(txt, "Show weather when unused", &ui_font_dm_11, COL_V_MUTED);

    s_idle_opt_val = ui_label(btn, "Never", &ui_font_fredoka_16, COL_V_CORAL);
    lv_obj_set_style_margin_right(s_idle_opt_val, 8, 0);
    ui_icon(btn, &ui_ico_chevron, 20, COL_V_MUTED);
    return btn;
}

static void make_night_toggle(lv_obj_t *col)
{
    lv_obj_t *row = lv_button_create(col);
    lv_obj_t *txt;

    ui_strip(row);
    ui_clickable(row);
    ui_style_plank(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 69);
    lv_obj_set_style_radius(row, 19, 0);
    lv_obj_set_style_pad_hor(row, 14, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(row, on_toggle_night, LV_EVENT_SHORT_CLICKED, NULL);

    (void)make_symbol_box(row, &ui_ico_moon, 42, 14, 24);
    txt = lv_obj_create(row);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "Night dimming", &ui_font_fredoka_16, COL_V_DEEP);
    ui_label(txt, "Lower brightness after 10 PM", &ui_font_dm_11, COL_V_MUTED);

    s_night_track = lv_obj_create(row);
    ui_strip(s_night_track);
    lv_obj_set_size(s_night_track, 40, 23);
    lv_obj_set_style_radius(s_night_track, 99, 0);
    lv_obj_set_style_bg_opa(s_night_track, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(s_night_track, 3, 0);

    s_night_knob = lv_obj_create(s_night_track);
    ui_strip(s_night_knob);
    lv_obj_set_size(s_night_knob, 17, 17);
    lv_obj_set_style_radius(s_night_knob, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_night_knob, LV_OPA_COVER, 0);
}

static void enter_sleep(lv_obj_t *root)
{
    lv_obj_t *col;
    lv_obj_t *hero;
    lv_obj_t *txt;
    lv_obj_t *note;

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    voyage_bg(root);
    ui_title_bar_voyage(root, "NIGHT WATCH", "Sleep display", on_back_settings, NULL, NULL);
    col = make_sub_col(root);

    hero = make_hero_card(col, 72);
    (void)make_symbol_box(hero, &ui_ico_moon, 52, 17, 32);
    txt = lv_obj_create(hero);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "DISPLAY TURNS OFF", &ui_font_dm_11, COL_V_MUTED);
    s_sleep_hero_val = ui_label(txt, "After 10 min", &ui_font_fredoka_16, COL_V_DEEP);

    ui_label(col, "SLEEP AFTER", &ui_font_dm_11, COL_V_MUTED);
    (void)make_sleep_timeout_row(col);
    ui_label(col, "IDLE AFTER", &ui_font_dm_11, COL_V_MUTED);
    (void)make_idle_timeout_row(col);
    make_night_toggle(col);

    note = lv_obj_create(col);
    ui_strip(note);
    lv_obj_set_width(note, lv_pct(100));
    lv_obj_set_height(note, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(note, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(note, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(note, 8, 0);
    ui_icon(note, &ui_ico_spark, 18, COL_V_CORAL);
    ui_label(note, "Tap the screen once to wake DeskDeck.", &ui_font_dm_11, COL_V_MUTED);

    s_seq = 0;
    poll_sleep();
}

static void poll_sleep(void)
{
    deck_obj_t set;
    char buf[24];

    if (s_sleep_hero_val == NULL || !deck_get_obj(s_id_settings, &set) || set.seq == s_seq) {
        return;
    }
    s_seq = set.seq;
    fmt_sleep(buf, sizeof(buf), set.attr.settings.sleep.min, false);
    lv_label_set_text(s_sleep_hero_val, buf);
    if (s_sleep_opt_val != NULL) {
        if (set.attr.settings.sleep.min == 0) {
            snprintf(buf, sizeof(buf), "Never");
        } else {
            snprintf(buf, sizeof(buf), "%u min", set.attr.settings.sleep.min);
        }
        lv_label_set_text(s_sleep_opt_val, buf);
    }
    if (s_idle_opt_val != NULL) {
        if (set.attr.settings.idle.min == 0) {
            snprintf(buf, sizeof(buf), "Never");
        } else {
            snprintf(buf, sizeof(buf), "%u min", set.attr.settings.idle.min);
        }
        lv_label_set_text(s_idle_opt_val, buf);
    }
    paint_toggle_night(set.attr.settings.sleep.night_dim);
}

static void exit_sleep(void)
{
    voyage_bg_exit();
    s_sleep_hero_val = NULL;
    s_sleep_opt_val = NULL;
    s_idle_opt_val = NULL;
    s_night_track = NULL;
    s_night_knob = NULL;
}

/* ---------------- Sleep Timeout Sub-Screen ---------------- */

static void on_back_sleep(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_SLEEP);
}

static void on_timeout_select(lv_event_t *e)
{
    uint8_t min = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    deck_act_arg_t arg = { .u8 = min };

    (void)deck_action(s_id_settings,
                      s_timeout_idle ? DECK_ACT_SET_IDLE : DECK_ACT_SET_SLEEP, &arg);
    ui_sm_post(EVENT_OPEN_SLEEP);
}

static void make_timeout_intro(lv_obj_t *col)
{
    lv_obj_t *intro = make_hero_card(col, 58);
    lv_obj_t *p;

    ui_icon(intro, &ui_ico_hourglass, 24, COL_V_CORAL);
    p = ui_label(intro,
                 s_timeout_idle
                     ? "Select how long DeskDeck waits with no touch before showing weather."
                     : "Select how long DeskDeck waits before turning off the display.",
                 &ui_font_dm_11, COL_V_MUTED);
    lv_label_set_long_mode(p, LV_LABEL_LONG_WRAP);
    lv_obj_set_flex_grow(p, 1);
}

static void make_timeout_row(lv_obj_t *card, size_t idx)
{
    const timeout_opt_t *opt = &s_timeout_options[idx];
    lv_obj_t *row = lv_button_create(card);
    lv_obj_t *txt;
    lv_obj_t *radio;
    lv_obj_t *chk;

    ui_strip(row);
    ui_clickable(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 51);
    lv_obj_set_style_pad_hor(row, 14, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    if (idx < 4) {
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_color(row, ui_col(COL_V_ROPE), 0);
    }
    lv_obj_add_event_cb(row, on_timeout_select, LV_EVENT_SHORT_CLICKED,
                        (void *)(uintptr_t)opt->min);

    txt = lv_obj_create(row);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, opt->label, &ui_font_fredoka_16, COL_V_DEEP);
    ui_label(txt, s_timeout_idle ? opt->idle_desc : opt->desc, &ui_font_dm_11, COL_V_MUTED);

    radio = lv_obj_create(row);
    ui_strip(radio);
    lv_obj_set_size(radio, 24, 24);
    lv_obj_set_style_radius(radio, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(radio, 1, 0);
    lv_obj_set_style_bg_opa(radio, LV_OPA_COVER, 0);
    chk = ui_icon(radio, &ui_ico_check, 16, COL_V_CREAM);
    lv_obj_center(chk);

    s_timeout_rows[idx] = row;
    s_timeout_radios[idx] = radio;
    s_timeout_checks[idx] = chk;
}

static void make_timeout_list(lv_obj_t *col)
{
    lv_obj_t *card = lv_obj_create(col);
    size_t i;

    ui_strip(card);
    ui_style_plank(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(card, 20, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_clip_corner(card, true, 0);

    for (i = 0; i < 5; i++) {
        make_timeout_row(card, i);
    }
}

static void enter_timeout(lv_obj_t *root)
{
    lv_obj_t *col;

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    voyage_bg(root);
    ui_title_bar_voyage(root, "NIGHT WATCH",
                        s_timeout_idle ? "Idle timeout" : "Screen timeout", on_back_sleep, NULL, NULL);
    col = make_sub_col(root);

    make_timeout_intro(col);
    make_timeout_list(col);

    s_seq = 0;
    poll_sleep_timeout();
}

static void enter_sleep_timeout(lv_obj_t *root)
{
    s_timeout_idle = false;
    enter_timeout(root);
}

static void enter_idle_timeout(lv_obj_t *root)
{
    s_timeout_idle = true;
    enter_timeout(root);
}

static void paint_timeout_row(size_t idx, bool selected)
{
    lv_obj_t *row = s_timeout_rows[idx];
    lv_obj_t *radio = s_timeout_radios[idx];
    lv_obj_t *chk = s_timeout_checks[idx];

    if (row == NULL || radio == NULL || chk == NULL) {
        return;
    }
    if (selected) {
        lv_obj_set_style_bg_color(row, ui_col(0xDBE8E1), 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(radio, ui_col(COL_V_CORAL), 0);
        lv_obj_set_style_bg_color(radio, ui_col(COL_V_CORAL), 0);
        lv_obj_set_hidden(chk, false);
    } else {
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_color(radio, ui_col(0xAE8551), 0);
        lv_obj_set_style_bg_color(radio, ui_col(0xFFF9E6), 0);
        lv_obj_set_hidden(chk, true);
    }
}

static void poll_sleep_timeout(void)
{
    deck_obj_t set;
    size_t i;

    if (s_timeout_rows[0] == NULL || !deck_get_obj(s_id_settings, &set) || set.seq == s_seq) {
        return;
    }
    s_seq = set.seq;
    for (i = 0; i < 5; i++) {
        paint_timeout_row(i, (s_timeout_idle ? set.attr.settings.idle.min
                                             : set.attr.settings.sleep.min) ==
                                 s_timeout_options[i].min);
    }
}

static void exit_sleep_timeout(void)
{
    voyage_bg_exit();
    size_t i;

    for (i = 0; i < 5; i++) {
        s_timeout_rows[i] = NULL;
        s_timeout_radios[i] = NULL;
        s_timeout_checks[i] = NULL;
    }
}

/* ---------------- Panel Info Sub-Screen ---------------- */

static lv_obj_t *make_info_row(lv_obj_t *list, const char *label, const char *val, bool last)
{
    lv_obj_t *row = lv_obj_create(list);
    lv_obj_t *v;

    lv_obj_t *lab;

    ui_strip(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 47);
    lv_obj_set_style_pad_hor(row, 18, 0);
    if (!last) {
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_color(row, ui_col(COL_V_ROPE), 0);
        lv_obj_set_style_border_opa(row, (lv_opa_t)46, 0);
    }
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lab = ui_label(row, label, &ui_font_dm_bold_11, COL_V_RUST);
    lv_obj_set_style_text_letter_space(lab, 1, 0);
    v = ui_label(row, val, &ui_font_fredoka_15, COL_V_DEEP);
    return v;
}

static void fmt_uptime(char *buf, size_t n)
{
#ifdef UI_SIM
    uint32_t sec = (uint32_t)(lv_tick_get() / 1000u);
#else
    uint32_t sec = (uint32_t)(esp_timer_get_time() / 1000000);
#endif
    uint32_t d = sec / 86400u, h = (sec / 3600u) % 24u, m = (sec / 60u) % 60u;

    if (d > 0u) {
        snprintf(buf, n, "%ud %uh %um", (unsigned)d, (unsigned)h, (unsigned)m);
    } else if (h > 0u) {
        snprintf(buf, n, "%uh %um", (unsigned)h, (unsigned)m);
    } else {
        snprintf(buf, n, "%um", (unsigned)m);
    }
}

static void fmt_free_mem(char *buf, size_t n)
{
#ifdef UI_SIM
    snprintf(buf, n, "4.3 MB free");
#else
    uint32_t kb = (uint32_t)(esp_get_free_heap_size() / 1024u);

    if (kb >= 1024u) {
        snprintf(buf, n, "%u.%u MB free", (unsigned)(kb / 1024u), (unsigned)(((kb % 1024u) * 10u) / 1024u));
    } else {
        snprintf(buf, n, "%u KB free", (unsigned)kb);
    }
#endif
}

static void fmt_ip(char *buf, size_t n, bool connected)
{
    if (!connected) {
        snprintf(buf, n, "--");
        return;
    }
#ifdef UI_SIM
    snprintf(buf, n, "192.168.1.47");
#else
    {
        esp_netif_t *nif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        esp_netif_ip_info_t ip;

        if (nif != NULL && esp_netif_get_ip_info(nif, &ip) == ESP_OK && ip.ip.addr != 0u) {
            snprintf(buf, n, IPSTR, IP2STR(&ip.ip));
        } else {
            snprintf(buf, n, "--");
        }
    }
#endif
}

static void on_reboot(lv_event_t *e)
{
    (void)e;
    hw_restart();
}

static void enter_info(lv_obj_t *root)
{
    lv_obj_t *col;
    lv_obj_t *hero;
    lv_obj_t *txt;
    lv_obj_t *list;
    lv_obj_t *reboot;

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    voyage_bg(root);
    ui_title_bar_voyage(root, "SHIP'S PAPERS", "Panel info", on_back_settings, NULL, NULL);
    col = make_sub_col(root);

    hero = make_hero_card(col, 86);
    (void)make_symbol_box(hero, &ui_ico_wrench, 52, 17, 33);
    txt = lv_obj_create(hero);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "DESK PANEL", &ui_font_dm_11, COL_V_CORAL);
    ui_label(txt, "DeskDeck", &ui_font_fredoka_19, COL_V_DEEP);
    ui_label(txt, "ESP32-S3 - 480x480", &ui_font_dm_11, COL_V_MUTED);

    list = lv_obj_create(col);
    ui_strip(list);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_height(list, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_margin_top(list, 4, 0);
    ui_style_plank(list);

    (void)make_info_row(list, "FIRMWARE", "v1.0.0", false);
    s_info_wifi = make_info_row(list, "WI-FI", "--", false);
    s_info_ip = make_info_row(list, "IP ADDRESS", "--", false);
    s_info_up = make_info_row(list, "UPTIME", "--", false);
    s_info_free = make_info_row(list, "FREE MEMORY", "--", true);

    reboot = lv_button_create(col);
    ui_strip(reboot);
    lv_obj_set_style_margin_top(reboot, 4, 0);
    ui_clickable(reboot);
    lv_obj_set_width(reboot, lv_pct(100));
    lv_obj_set_height(reboot, 44);
    ui_style_coral_button(reboot);
    lv_obj_center(ui_label(reboot, "Reboot", &ui_font_fredoka_16, COL_V_CREAM));
    lv_obj_add_event_cb(reboot, on_reboot, LV_EVENT_SHORT_CLICKED, NULL);

    s_seq = 0;
    poll_info();
}

static void poll_info(void)
{
    deck_obj_t set;
    char buf[48];
    bool connected;

    if (s_info_up == NULL || !deck_get_obj(s_id_settings, &set)) {
        return;
    }
    connected = set.attr.settings.wifi.state == DECK_WIFI_STATE_CONNECTED;
    lv_label_set_text(s_info_wifi, connected ? set.attr.settings.wifi.ssid : "Not connected");
    fmt_ip(buf, sizeof(buf), connected);
    lv_label_set_text(s_info_ip, buf);
    fmt_uptime(buf, sizeof(buf));
    lv_label_set_text(s_info_up, buf);
    fmt_free_mem(buf, sizeof(buf));
    lv_label_set_text(s_info_free, buf);
}

static void exit_info(void)
{
    voyage_bg_exit();
    s_info_wifi = NULL;
    s_info_ip = NULL;
    s_info_up = NULL;
    s_info_free = NULL;
}

void scr_settings_reg(void)
{
    static const ui_scr_ops_t ops_main = {
        .state = STATE_SETTINGS,
        .on_entry = enter_settings,
        .on_do = poll_settings,
        .on_exit = exit_settings,
    };
    static const ui_scr_ops_t ops_wifi = {
        .state = STATE_WIFI,
        .on_entry = enter_wifi,
        .on_do = poll_wifi,
        .on_exit = exit_wifi,
    };
    static const ui_scr_ops_t ops_sleep = {
        .state = STATE_SLEEP,
        .on_entry = enter_sleep,
        .on_do = poll_sleep,
        .on_exit = exit_sleep,
    };
    static const ui_scr_ops_t ops_sleep_timeout = {
        .state = STATE_SLEEP_TIMEOUT,
        .on_entry = enter_sleep_timeout,
        .on_do = poll_sleep_timeout,
        .on_exit = exit_sleep_timeout,
    };
    static const ui_scr_ops_t ops_idle_timeout = {
        .state = STATE_IDLE_TIMEOUT,
        .on_entry = enter_idle_timeout,
        .on_do = poll_sleep_timeout,
        .on_exit = exit_sleep_timeout,
    };
    static const ui_scr_ops_t ops_info = {
        .state = STATE_INFO,
        .on_entry = enter_info,
        .on_do = poll_info,
        .on_exit = exit_info,
    };

    ui_scr_reg(&ops_main);
    ui_scr_reg(&ops_wifi);
    ui_scr_reg(&ops_sleep);
    ui_scr_reg(&ops_sleep_timeout);
    ui_scr_reg(&ops_idle_timeout);
    ui_scr_reg(&ops_info);
}
