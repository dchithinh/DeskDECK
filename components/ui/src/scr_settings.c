#include "ui_scr.h"

#include "deck/deck.h"
#include "hal/hal.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *label;
    const char *desc;
    uint8_t min;
} timeout_opt_t;

static const timeout_opt_t s_timeout_options[5] = {
    { "2 min", "Best for saving power", 2 },
    { "5 min", "Short idle time", 5 },
    { "10 min", "Recommended", 10 },
    { "30 min", "Keep controls visible", 30 },
    { "Never", "Display always stays on", 0 },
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
static lv_obj_t *s_wifi_dd;
static lv_obj_t *s_wifi_sel_ssid;
static lv_obj_t *s_wifi_sel_sig;
static lv_obj_t *s_wifi_pass_ta;
static lv_obj_t *s_wifi_btn;
static lv_obj_t *s_wifi_btn_ico;
static lv_obj_t *s_wifi_btn_lab;
static lv_obj_t *s_wifi_cur_card;
static lv_obj_t *s_wifi_sec_label;
static lv_obj_t *s_wifi_kb;
static uint8_t s_wifi_scan_ticks;

/* Sleep Sub-Screen widgets */
static lv_obj_t *s_sleep_hero_val;
static lv_obj_t *s_sleep_opt_val;
static lv_obj_t *s_night_track;
static lv_obj_t *s_night_knob;

/* Sleep Timeout Sub-Screen widgets */
static lv_obj_t *s_timeout_rows[5];
static lv_obj_t *s_timeout_radios[5];
static lv_obj_t *s_timeout_checks[5];

/* Info Sub-Screen widgets */
static lv_obj_t *s_info_net;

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

static const char *find_ap_signal(const deck_settings_wifi_t *w)
{
    uint8_t i;

    for (i = 0; i < w->ap_count; i++) {
        if (strncmp(w->aps[i].ssid, w->ssid, DECK_SSID_LEN) == 0) {
            return rssi_label(w->aps[i].rssi);
        }
    }
    return "Strong";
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
    return col;
}

static lv_obj_t *make_symbol_box(lv_obj_t *parent, const lv_image_dsc_t *src,
                                 int32_t box_sz, int32_t radius, int32_t ico_sz)
{
    lv_obj_t *icon = lv_obj_create(parent);

    ui_strip(icon);
    lv_obj_set_size(icon, box_sz, box_sz);
    lv_obj_set_style_radius(icon, radius, 0);
    lv_obj_set_style_bg_color(icon, lv_color_hex(0x2A3318), 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_right(icon, 12, 0);
    ui_icon(icon, src, ico_sz, COL_LIME);
    lv_obj_center(lv_obj_get_child(icon, 0));
    return icon;
}

static lv_obj_t *make_hero_card(lv_obj_t *parent, int32_t h)
{
    lv_obj_t *card = lv_obj_create(parent);

    ui_strip(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, h);
    lv_obj_set_style_radius(card, 21, 0);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x22261D), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(0x3E4627), 0);
    lv_obj_set_style_pad_hor(card, 15, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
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
    ui_style_card(row);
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
    ui_label(txt, title, &ui_font_sg_16, COL_INK);
    {
        lv_obj_t *s = ui_label(txt, sub, &ui_font_dm_14, COL_MUTED);
        if (sub_out != NULL) {
            *sub_out = s;
        }
    }
    if (trail != NULL) {
        lv_obj_t *t = ui_label(row, trail, &ui_font_dm_11, COL_LIME);
        lv_obj_set_style_margin_right(t, 6, 0);
        if (trail_out != NULL) {
            *trail_out = t;
        }
    }
    ui_icon(row, &ui_ico_chevron, 20, COL_MUTED);
    return row;
}

static void make_brightness_card(lv_obj_t *list, uint8_t init_bl)
{
    lv_obj_t *range = lv_obj_create(list);
    lv_obj_t *head;
    lv_obj_t *txt;

    ui_strip(range);
    ui_style_card(range);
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

    (void)make_symbol_box(head, &ui_ico_sun, 42, 14, 24);

    txt = lv_obj_create(head);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "Brightness", &ui_font_sg_16, COL_INK);
    ui_label(txt, "Display intensity", &ui_font_dm_14, COL_MUTED);
    s_bright_lab = ui_label(head, "80%", &ui_font_sg_16, COL_LIME);

    s_slider = lv_slider_create(range);
    lv_obj_set_width(s_slider, lv_pct(100));
    lv_obj_set_style_margin_top(s_slider, 16, 0);
    lv_slider_set_range(s_slider, 20, 100);
    lv_slider_set_value(s_slider, (int32_t)init_bl, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_slider, ui_col(0x45483F), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_slider, ui_col(COL_LIME), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_slider, ui_col(COL_FACE), LV_PART_KNOB);
    lv_obj_set_style_border_width(s_slider, 4, LV_PART_KNOB);
    lv_obj_set_style_border_color(s_slider, ui_col(COL_LIME), LV_PART_KNOB);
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

    ui_title_bar(root, "PANEL CONTROLS", "Settings");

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
    setting_row(list, &ui_ico_settings, "Panel info", "ESP32-S3 - v1.0", NULL,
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
        lv_obj_set_style_bg_color(s_wifi_cur_dot, ui_col(COL_LIME), 0);
        lv_obj_set_style_shadow_width(s_wifi_cur_dot, 8, 0);
        lv_obj_set_style_shadow_color(s_wifi_cur_dot, ui_col(COL_LIME), 0);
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
        lv_obj_set_style_bg_color(s_wifi_cur_dot, ui_col(0x575B52), 0);
        lv_obj_set_style_shadow_width(s_wifi_cur_dot, 0, 0);
        break;
    }
}

static void apply_wifi_status_labels(deck_wifi_state_t state)
{
    const char *state_txt = "SELECTED NETWORK";
    const char *btn_txt = "Connect";
    const lv_image_dsc_t *ico = &ui_ico_wifi;

    switch (state) {
    case DECK_WIFI_STATE_CONNECTED:
        state_txt = "CONNECTED TO";
        btn_txt = "Connected";
        ico = &ui_ico_check;
        break;
    case DECK_WIFI_STATE_CONNECTING:
        state_txt = "CONNECTING...";
        btn_txt = "Connecting...";
        break;
    case DECK_WIFI_STATE_AUTH_FAIL:
        state_txt = "INCORRECT PASSWORD";
        btn_txt = "Try Again";
        break;
    case DECK_WIFI_STATE_FAIL:
        state_txt = "CONNECTION FAILED";
        btn_txt = "Try Again";
        break;
    default:
        break;
    }
    if (s_wifi_cur_state != NULL) {
        lv_label_set_text(s_wifi_cur_state, state_txt);
    }
    if (s_wifi_btn_lab != NULL) {
        lv_label_set_text(s_wifi_btn_lab, btn_txt);
    }
    if (s_wifi_btn_ico != NULL) {
        lv_image_set_src(s_wifi_btn_ico, ico);
    }
}

static void update_wifi_btn_state(deck_wifi_state_t state)
{
    const char *pw;
    bool en;

    if (s_wifi_btn == NULL) {
        return;
    }
    if (state == DECK_WIFI_STATE_CONNECTING) {
        lv_obj_set_style_opa(s_wifi_btn, (lv_opa_t)120, 0);
        return;
    }
    pw = s_wifi_pass_ta != NULL ? lv_textarea_get_text(s_wifi_pass_ta) : "";
    en = (state == DECK_WIFI_STATE_CONNECTED) || (pw != NULL && pw[0] != '\0');
    lv_obj_set_style_opa(s_wifi_btn, en ? LV_OPA_COVER : (lv_opa_t)89, 0);
}

static void sync_wifi_dropdown(const deck_settings_wifi_t *w)
{
    char opts[DECK_WIFI_AP_MAX * (DECK_SSID_LEN + 2)];
    const char *cur_opts;
    size_t pos = 0;
    uint8_t i;
    uint32_t sel = 0;

    if (s_wifi_dd == NULL || w->ap_count == 0) {
        return;
    }
    opts[0] = '\0';
    for (i = 0; i < w->ap_count; i++) {
        int r = snprintf(opts + pos, sizeof(opts) - pos, "%s%s",
                         i > 0 ? "\n" : "", w->aps[i].ssid);
        if (r > 0 && pos + (size_t)r < sizeof(opts)) {
            pos += (size_t)r;
        }
        if (strncmp(w->aps[i].ssid, w->ssid, DECK_SSID_LEN) == 0) {
            sel = i;
        }
    }
    cur_opts = lv_dropdown_get_options(s_wifi_dd);
    if (cur_opts == NULL || strcmp(cur_opts, opts) != 0) {
        lv_dropdown_set_options(s_wifi_dd, opts);
    }
    if (lv_dropdown_get_selected(s_wifi_dd) != sel) {
        lv_dropdown_set_selected(s_wifi_dd, sel);
    }
}

static void on_wifi_dd_open(lv_event_t *e)
{
    lv_obj_t *dd = lv_event_get_target_obj(e);
    lv_obj_t *list = lv_dropdown_get_list(dd);

    hide_wifi_keyboard();
    if (list == NULL) {
        return;
    }
    lv_obj_set_scrollable(list, false);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_color(list, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(list, 1, 0);
    lv_obj_set_style_border_color(list, ui_col(COL_LINE), 0);
    lv_obj_set_style_radius(list, 14, 0);
    lv_obj_set_style_pad_all(list, 12, 0);
    lv_obj_set_style_text_line_space(list, 12, 0);
    lv_obj_set_style_text_font(list, &ui_font_dm_14, 0);
    lv_obj_set_style_text_color(list, ui_col(COL_INK), 0);
    lv_obj_set_style_bg_color(list, ui_col(COL_LIME), LV_PART_SELECTED | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(list, ui_col(COL_LIME_INK), LV_PART_SELECTED | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(list, ui_col(0x2A3318), LV_PART_SELECTED | LV_STATE_PRESSED);
    lv_obj_set_style_text_color(list, ui_col(COL_INK), LV_PART_SELECTED | LV_STATE_PRESSED);
}

static void on_wifi_dd_changed(lv_event_t *e)
{
    lv_obj_t *dd = lv_event_get_target_obj(e);
    uint32_t idx = lv_dropdown_get_selected(dd);
    deck_act_arg_t arg = { .u8 = (uint8_t)idx };

    (void)deck_action(s_id_settings, DECK_ACT_SELECT_WIFI, &arg);
    if (s_wifi_pass_ta != NULL) {
        lv_textarea_set_text(s_wifi_pass_ta, "");
    }
    poll_wifi();
}

static void on_pass_changed(lv_event_t *e)
{
    deck_obj_t set;

    (void)e;
    if (deck_get_obj(s_id_settings, &set)) {
        update_wifi_btn_state(set.attr.settings.wifi.state);
    }
}

static void do_connect_wifi(void)
{
    deck_obj_t set;
    const char *pw;
    deck_act_arg_t arg = {0};

    if (!deck_get_obj(s_id_settings, &set)) {
        return;
    }
    if (set.attr.settings.wifi.state == DECK_WIFI_STATE_CONNECTING) {
        return;
    }
    pw = s_wifi_pass_ta != NULL ? lv_textarea_get_text(s_wifi_pass_ta) : "";
    if (set.attr.settings.wifi.state != DECK_WIFI_STATE_CONNECTED &&
        (pw == NULL || pw[0] == '\0')) {
        return;
    }
    arg.s = pw;
    (void)deck_action(s_id_settings, DECK_ACT_CONNECT_WIFI, &arg);
    poll_wifi();
}

/* Collapse the header rows while typing so the password field stays above the keyboard. */
static void set_wifi_typing(bool typing)
{
    if (s_wifi_cur_card != NULL) {
        lv_obj_set_hidden(s_wifi_cur_card, typing);
    }
    if (s_wifi_sec_label != NULL) {
        lv_obj_set_hidden(s_wifi_sec_label, typing);
    }
    if (s_wifi_pass_ta != NULL) {
        lv_obj_set_style_border_color(s_wifi_pass_ta,
                                      ui_col(typing ? COL_LIME : COL_LINE), 0);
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
    if (s_wifi_dd != NULL && lv_dropdown_is_open(s_wifi_dd)) {
        lv_dropdown_close(s_wifi_dd);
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

static void on_kb_ready(lv_event_t *e)
{
    (void)e;
    hide_wifi_keyboard();
    do_connect_wifi();
}

static void on_kb_cancel(lv_event_t *e)
{
    (void)e;
    hide_wifi_keyboard();
}

static void style_wifi_keyboard(lv_obj_t *kb)
{
    lv_obj_set_style_bg_color(kb, ui_col(COL_BG), 0);
    lv_obj_set_style_bg_opa(kb, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(kb, 1, 0);
    lv_obj_set_style_border_side(kb, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_color(kb, ui_col(COL_LINE), 0);
    lv_obj_set_style_pad_all(kb, 6, 0);
    lv_obj_set_style_pad_gap(kb, 5, 0);
    /* Montserrat carries the LV_SYMBOL_* glyphs (backspace, OK, ...) used by the key map. */
    lv_obj_set_style_text_font(kb, &lv_font_montserrat_16, LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb, ui_col(COL_INK), LV_PART_ITEMS);
    lv_obj_set_style_bg_color(kb, ui_col(COL_CARD), LV_PART_ITEMS);
    lv_obj_set_style_bg_opa(kb, LV_OPA_COVER, LV_PART_ITEMS);
    lv_obj_set_style_border_width(kb, 1, LV_PART_ITEMS);
    lv_obj_set_style_border_color(kb, ui_col(COL_LINE), LV_PART_ITEMS);
    lv_obj_set_style_radius(kb, 9, LV_PART_ITEMS);
    lv_obj_set_style_shadow_width(kb, 0, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(kb, ui_col(0x2A3318), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(kb, ui_col(COL_LIME), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(kb, ui_col(COL_LIME), LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_text_color(kb, ui_col(COL_LIME_INK), LV_PART_ITEMS | LV_STATE_PRESSED);
}

static void make_wifi_keyboard(void)
{
    s_wifi_kb = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(s_wifi_kb, 480, 200);
    lv_obj_align(s_wifi_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    style_wifi_keyboard(s_wifi_kb);
    lv_obj_add_event_cb(s_wifi_kb, on_kb_ready, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(s_wifi_kb, on_kb_cancel, LV_EVENT_CANCEL, NULL);
    lv_obj_set_hidden(s_wifi_kb, true);
}

static void on_connect_wifi(lv_event_t *e)
{
    (void)e;
    hide_wifi_keyboard();
    do_connect_wifi();
}

static void make_wifi_current_card(lv_obj_t *col)
{
    lv_obj_t *cur = make_hero_card(col, 72);
    lv_obj_t *txt;

    s_wifi_cur_card = cur;
    (void)make_symbol_box(cur, &ui_ico_wifi, 42, 14, 24);
    txt = lv_obj_create(cur);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    s_wifi_cur_state = ui_label(txt, "CONNECTED TO", &ui_font_dm_11, COL_MUTED);
    s_wifi_cur_ssid = ui_label(txt, "Desk Network", &ui_font_sg_16, COL_INK);

    s_wifi_cur_dot = lv_obj_create(cur);
    ui_strip(s_wifi_cur_dot);
    lv_obj_set_size(s_wifi_cur_dot, 9, 9);
    lv_obj_set_style_radius(s_wifi_cur_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_wifi_cur_dot, LV_OPA_COVER, 0);
}

static void make_wifi_select_card(lv_obj_t *col)
{
    lv_obj_t *sel = lv_obj_create(col);
    lv_obj_t *row;
    lv_obj_t *txt;

    ui_strip(sel);
    ui_style_card(sel);
    lv_obj_set_width(sel, lv_pct(100));
    lv_obj_set_height(sel, 64);
    lv_obj_set_style_radius(sel, 17, 0);

    row = lv_obj_create(sel);
    ui_strip(row);
    lv_obj_set_size(row, lv_pct(100), lv_pct(100));
    lv_obj_set_style_pad_hor(row, 14, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 11, 0);

    ui_icon(row, &ui_ico_wifi, 22, COL_LIME);

    txt = lv_obj_create(row);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    s_wifi_sel_ssid = ui_label(txt, "Desk Network", &ui_font_sg_16, COL_INK);
    s_wifi_sel_sig = ui_label(txt, "Strong signal - Secured", &ui_font_dm_11, COL_MUTED);

    ui_icon(row, &ui_ico_chevron, 20, COL_MUTED);

    s_wifi_dd = lv_dropdown_create(sel);
    ui_strip(s_wifi_dd);
    ui_clickable(s_wifi_dd);
    lv_obj_set_floating(s_wifi_dd, true);
    lv_obj_set_size(s_wifi_dd, lv_pct(100), lv_pct(100));
    lv_dropdown_set_text_static(s_wifi_dd, "");
    lv_dropdown_set_symbol(s_wifi_dd, NULL);
    lv_obj_add_event_cb(s_wifi_dd, on_wifi_dd_open, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(s_wifi_dd, on_wifi_dd_changed, LV_EVENT_VALUE_CHANGED, NULL);
}

static void make_wifi_form(lv_obj_t *col)
{
    ui_label(col, "PASSWORD", &ui_font_dm_11, COL_MUTED);

    s_wifi_pass_ta = lv_textarea_create(col);
    lv_obj_set_width(s_wifi_pass_ta, lv_pct(100));
    lv_obj_set_height(s_wifi_pass_ta, 43);
    lv_textarea_set_one_line(s_wifi_pass_ta, true);
    lv_textarea_set_password_mode(s_wifi_pass_ta, true);
    lv_textarea_set_placeholder_text(s_wifi_pass_ta, "Enter network password");
    lv_textarea_set_password_bullet(s_wifi_pass_ta, "•");
    lv_obj_set_style_bg_color(s_wifi_pass_ta, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(s_wifi_pass_ta, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_wifi_pass_ta, 1, 0);
    lv_obj_set_style_border_color(s_wifi_pass_ta, ui_col(COL_LINE), 0);
    lv_obj_set_style_radius(s_wifi_pass_ta, 14, 0);
    lv_obj_set_style_text_font(s_wifi_pass_ta, &ui_font_dm_14, 0);
    lv_obj_set_style_text_color(s_wifi_pass_ta, ui_col(COL_INK), 0);
    lv_obj_set_style_text_color(s_wifi_pass_ta, ui_col(COL_MUTED), LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_add_event_cb(s_wifi_pass_ta, on_pass_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(s_wifi_pass_ta, on_pass_click, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(s_wifi_pass_ta, on_pass_click, LV_EVENT_FOCUSED, NULL);

    s_wifi_btn = lv_button_create(col);
    ui_strip(s_wifi_btn);
    ui_clickable(s_wifi_btn);
    lv_obj_set_width(s_wifi_btn, lv_pct(100));
    lv_obj_set_height(s_wifi_btn, 44);
    lv_obj_set_style_radius(s_wifi_btn, 15, 0);
    lv_obj_set_style_bg_color(s_wifi_btn, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(s_wifi_btn, LV_OPA_COVER, 0);
    lv_obj_set_flex_flow(s_wifi_btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_wifi_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(s_wifi_btn, 8, 0);
    s_wifi_btn_ico = ui_icon(s_wifi_btn, &ui_ico_check, 20, COL_LIME_INK);
    s_wifi_btn_lab = ui_label(s_wifi_btn, "Connected", &ui_font_dm_14, COL_LIME_INK);
    lv_obj_add_event_cb(s_wifi_btn, on_connect_wifi, LV_EVENT_SHORT_CLICKED, NULL);
}

static void enter_wifi(lv_obj_t *root)
{
    lv_obj_t *col;

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    (void)deck_action(s_id_settings, DECK_ACT_SCAN_WIFI, NULL);
    ui_title_bar_back(root, "CONNECTIVITY", "Wi-Fi", on_back_settings);
    col = make_sub_col(root);

    make_wifi_current_card(col);
    s_wifi_sec_label = ui_label(col, "AVAILABLE NETWORKS", &ui_font_dm_11, COL_MUTED);
    make_wifi_select_card(col);
    make_wifi_form(col);
    make_wifi_keyboard();

    s_wifi_scan_ticks = 10;
    s_seq = 0;
    poll_wifi();
}

static void poll_wifi(void)
{
    deck_obj_t set;
    char sig_buf[40];

    if (s_wifi_scan_ticks > 0 && (s_wifi_dd == NULL || !lv_dropdown_is_open(s_wifi_dd))) {
        s_wifi_scan_ticks--;
        (void)deck_action(s_id_settings, DECK_ACT_SCAN_WIFI, NULL);
    }
    if (s_wifi_cur_ssid == NULL || !deck_get_obj(s_id_settings, &set) || set.seq == s_seq) {
        return;
    }
    s_seq = set.seq;
    apply_wifi_status_labels(set.attr.settings.wifi.state);
    apply_wifi_dot(set.attr.settings.wifi.state);
    update_wifi_btn_state(set.attr.settings.wifi.state);
    lv_label_set_text(s_wifi_cur_ssid, set.attr.settings.wifi.ssid);

    if (s_wifi_sel_ssid != NULL) {
        lv_label_set_text(s_wifi_sel_ssid, set.attr.settings.wifi.ssid);
    }
    sync_wifi_dropdown(&set.attr.settings.wifi);
    snprintf(sig_buf, sizeof(sig_buf), "%s signal - Secured",
             find_ap_signal(&set.attr.settings.wifi));
    lv_label_set_text(s_wifi_sel_sig, sig_buf);
}

static void exit_wifi(void)
{
    if (s_wifi_kb != NULL) {
        lv_obj_delete(s_wifi_kb);
        s_wifi_kb = NULL;
    }
    s_wifi_cur_card = NULL;
    s_wifi_sec_label = NULL;
    s_wifi_cur_state = NULL;
    s_wifi_cur_ssid = NULL;
    s_wifi_cur_dot = NULL;
    s_wifi_dd = NULL;
    s_wifi_sel_ssid = NULL;
    s_wifi_sel_sig = NULL;
    s_wifi_pass_ta = NULL;
    s_wifi_btn = NULL;
    s_wifi_btn_ico = NULL;
    s_wifi_btn_lab = NULL;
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
    lv_obj_set_style_bg_color(s_night_track, ui_col(nd ? COL_LIME : 0x4A4D46), 0);
    lv_obj_set_style_bg_color(s_night_knob, ui_col(nd ? COL_LIME_INK : 0xA9ADA4), 0);
    lv_obj_align(s_night_knob, nd ? LV_ALIGN_RIGHT_MID : LV_ALIGN_LEFT_MID, 0, 0);
}

static void on_open_timeout_scr(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_SLEEP_TIMEOUT);
}

static lv_obj_t *make_sleep_timeout_row(lv_obj_t *col)
{
    lv_obj_t *btn = lv_button_create(col);
    lv_obj_t *txt;

    ui_strip(btn);
    ui_clickable(btn);
    ui_style_card(btn);
    lv_obj_set_width(btn, lv_pct(100));
    lv_obj_set_height(btn, 72);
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
    ui_label(txt, "Screen timeout", &ui_font_sg_16, COL_INK);
    ui_label(txt, "Choose when the display sleeps", &ui_font_dm_11, COL_MUTED);

    s_sleep_opt_val = ui_label(btn, "10 min", &ui_font_sg_16, COL_LIME);
    lv_obj_set_style_margin_right(s_sleep_opt_val, 8, 0);
    ui_icon(btn, &ui_ico_chevron, 20, COL_MUTED);
    return btn;
}

static void make_night_toggle(lv_obj_t *col)
{
    lv_obj_t *row = lv_button_create(col);
    lv_obj_t *txt;

    ui_strip(row);
    ui_clickable(row);
    ui_style_card(row);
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
    ui_label(txt, "Night dimming", &ui_font_sg_16, COL_INK);
    ui_label(txt, "Lower brightness after 10 PM", &ui_font_dm_11, COL_MUTED);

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
    ui_title_bar_back(root, "POWER CONTROL", "Sleep display", on_back_settings);
    col = make_sub_col(root);

    hero = make_hero_card(col, 82);
    (void)make_symbol_box(hero, &ui_ico_moon, 52, 17, 32);
    txt = lv_obj_create(hero);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "DISPLAY TURNS OFF", &ui_font_dm_11, COL_MUTED);
    s_sleep_hero_val = ui_label(txt, "After 10 min", &ui_font_sg_16, COL_INK);

    ui_label(col, "SLEEP AFTER", &ui_font_dm_11, COL_MUTED);
    (void)make_sleep_timeout_row(col);
    make_night_toggle(col);

    note = lv_obj_create(col);
    ui_strip(note);
    lv_obj_set_width(note, lv_pct(100));
    lv_obj_set_height(note, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(note, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(note, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(note, 8, 0);
    ui_icon(note, &ui_ico_spark, 18, COL_LIME);
    ui_label(note, "Tap the screen once to wake DeskDeck.", &ui_font_dm_11, COL_MUTED);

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
    paint_toggle_night(set.attr.settings.sleep.night_dim);
}

static void exit_sleep(void)
{
    s_sleep_hero_val = NULL;
    s_sleep_opt_val = NULL;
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

    (void)deck_action(s_id_settings, DECK_ACT_SET_SLEEP, &arg);
    ui_sm_post(EVENT_OPEN_SLEEP);
}

static void make_timeout_intro(lv_obj_t *col)
{
    lv_obj_t *intro = make_hero_card(col, 58);
    lv_obj_t *p;

    ui_icon(intro, &ui_ico_clock, 24, COL_LIME);
    p = ui_label(intro, "Select how long DeskDeck waits before turning off the display.",
                 &ui_font_dm_11, COL_MUTED);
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
        lv_obj_set_style_border_color(row, ui_col(COL_LINE), 0);
    }
    lv_obj_add_event_cb(row, on_timeout_select, LV_EVENT_SHORT_CLICKED,
                        (void *)(uintptr_t)opt->min);

    txt = lv_obj_create(row);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, opt->label, &ui_font_sg_16, COL_INK);
    ui_label(txt, opt->desc, &ui_font_dm_11, COL_MUTED);

    radio = lv_obj_create(row);
    ui_strip(radio);
    lv_obj_set_size(radio, 24, 24);
    lv_obj_set_style_radius(radio, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(radio, 1, 0);
    lv_obj_set_style_bg_opa(radio, LV_OPA_COVER, 0);
    chk = ui_icon(radio, &ui_ico_check, 16, COL_LIME_INK);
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
    ui_style_card(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(card, 20, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_clip_corner(card, true, 0);

    for (i = 0; i < 5; i++) {
        make_timeout_row(card, i);
    }
}

static void enter_sleep_timeout(lv_obj_t *root)
{
    lv_obj_t *col;

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    ui_title_bar_back(root, "SLEEP DISPLAY", "Screen timeout", on_back_sleep);
    col = make_sub_col(root);

    make_timeout_intro(col);
    make_timeout_list(col);

    s_seq = 0;
    poll_sleep_timeout();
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
        lv_obj_set_style_bg_color(row, ui_col(0x272B1E), 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(radio, ui_col(COL_LIME), 0);
        lv_obj_set_style_bg_color(radio, ui_col(COL_LIME), 0);
        lv_obj_set_hidden(chk, false);
    } else {
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_color(radio, ui_col(0x51554C), 0);
        lv_obj_set_style_bg_color(radio, ui_col(0x55594F), 0);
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
        paint_timeout_row(i, set.attr.settings.sleep.min == s_timeout_options[i].min);
    }
}

static void exit_sleep_timeout(void)
{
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

    ui_strip(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 40);
    lv_obj_set_style_pad_hor(row, 14, 0);
    if (!last) {
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_color(row, ui_col(COL_LINE), 0);
    }
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_label(row, label, &ui_font_dm_11, COL_MUTED);
    v = ui_label(row, val, &ui_font_sg_12, COL_INK);
    return v;
}

static void enter_info(lv_obj_t *root)
{
    lv_obj_t *col;
    lv_obj_t *hero;
    lv_obj_t *txt;
    lv_obj_t *list;
    lv_obj_t *rdy;
    lv_obj_t *dot;
    lv_obj_t *rtxt;

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    ui_title_bar_back(root, "ABOUT DESKDECK", "Panel info", on_back_settings);
    col = make_sub_col(root);

    hero = make_hero_card(col, 86);
    (void)make_symbol_box(hero, &ui_ico_settings, 52, 17, 33);
    txt = lv_obj_create(hero);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, "DESK PANEL", &ui_font_dm_11, COL_LIME);
    ui_label(txt, "DeskDeck", &ui_font_sg_22, COL_INK);
    ui_label(txt, "ESP32-S3 - 480 × 480", &ui_font_dm_11, COL_MUTED);

    list = lv_obj_create(col);
    ui_strip(list);
    ui_style_card(list);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_height(list, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(list, 19, 0);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);

    (void)make_info_row(list, "Software", "DeskDeck OS 1.0.0", false);
    (void)make_info_row(list, "Processor", "ESP32-S3 - Dual-core", false);
    (void)make_info_row(list, "Memory", "8 MB PSRAM", false);
    (void)make_info_row(list, "Display", "4.0 inch - 480 × 480", false);
    s_info_net = make_info_row(list, "Network", "Desk Network", true);

    rdy = lv_obj_create(col);
    ui_strip(rdy);
    lv_obj_set_width(rdy, lv_pct(100));
    lv_obj_set_height(rdy, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(rdy, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(rdy, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(rdy, 10, 0);

    dot = lv_obj_create(rdy);
    ui_strip(dot);
    lv_obj_set_size(dot, 9, 9);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(dot, ui_col(COL_LIME), 0);
    lv_obj_set_style_shadow_width(dot, 8, 0);
    lv_obj_set_style_shadow_color(dot, ui_col(COL_LIME), 0);
    lv_obj_set_style_shadow_opa(dot, LV_OPA_40, 0);

    rtxt = lv_obj_create(rdy);
    ui_strip(rtxt);
    lv_obj_set_size(rtxt, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(rtxt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(rtxt, 3, 0);
    ui_label(rtxt, "System ready", &ui_font_dm_11, COL_INK);
    ui_label(rtxt, "All services are running normally", &ui_font_dm_11, COL_MUTED);

    s_seq = 0;
    poll_info();
}

static void poll_info(void)
{
    deck_obj_t set;

    if (s_info_net == NULL || !deck_get_obj(s_id_settings, &set) || set.seq == s_seq) {
        return;
    }
    s_seq = set.seq;
    lv_label_set_text(s_info_net,
                      set.attr.settings.wifi.on ? set.attr.settings.wifi.ssid : "Not connected");
}

static void exit_info(void)
{
    s_info_net = NULL;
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
    ui_scr_reg(&ops_info);
}
