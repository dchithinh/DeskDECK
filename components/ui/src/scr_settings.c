#include "ui_scr.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stdio.h>

static lv_obj_t *s_bright_lab;
static lv_obj_t *s_slider;
static lv_obj_t *s_wifi_sub;
static uint32_t s_seq;
static deck_id_t s_id_panel;

static void poll_settings(void);

static void on_bright(lv_event_t *e)
{
    int32_t v = lv_slider_get_value(lv_event_get_target_obj(e));
    deck_act_arg_t arg = { .u8 = (uint8_t)v };
    (void)deck_action(s_id_panel, DECK_ACT_SET_BACKLIGHT, &arg);
    poll_settings();
}

static lv_obj_t *setting_row(lv_obj_t *list, const lv_image_dsc_t *src, const char *title,
                            const char *sub, const char *trail, lv_obj_t **sub_out)
{
    lv_obj_t *row = lv_obj_create(list);
    lv_obj_t *icon;
    lv_obj_t *txt;

    ui_strip(row);
    ui_style_card(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 70);
    lv_obj_set_style_pad_hor(row, 15, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    icon = lv_obj_create(row);
    ui_strip(icon);
    lv_obj_set_size(icon, 42, 42);
    lv_obj_set_style_radius(icon, 14, 0);
    lv_obj_set_style_bg_color(icon, lv_color_hex(0x2A3318), 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_right(icon, 12, 0);
    ui_icon(icon, src, 24, COL_LIME);
    lv_obj_center(lv_obj_get_child(icon, 0));

    txt = lv_obj_create(row);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    ui_label(txt, title, &ui_font_sg_16, COL_INK);
    {
        lv_obj_t *s = ui_label(txt, sub, &ui_font_dm_14, COL_MUTED);
        if (sub_out != NULL) {
            *sub_out = s;
        }
    }
    if (trail != NULL) {
        ui_label(row, trail, &ui_font_dm_14, COL_LIME);
    }
    ui_icon(row, &ui_ico_chevron, 20, COL_MUTED);
    return row;
}

static void enter_settings(lv_obj_t *root)
{
    lv_obj_t *list;
    lv_obj_t *range;
    lv_obj_t *head;
    lv_obj_t *icon;
    lv_obj_t *txt;
    deck_snapshot_t snap;
    const deck_obj_t *panel;

    s_id_panel = deck_create(DECK_TYPE_PANEL, "Panel");
    deck_get(&snap);
    panel = deck_snap_type(&snap, DECK_TYPE_PANEL);
    ui_title_bar(root, "PANEL CONTROLS", "Settings");

    list = lv_obj_create(root);
    ui_strip(list);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_flex_grow(list, 1);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 10, 0);
    lv_obj_set_style_pad_top(list, 12, 0);

    range = lv_obj_create(list);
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

    icon = lv_obj_create(head);
    ui_strip(icon);
    lv_obj_set_size(icon, 42, 42);
    lv_obj_set_style_radius(icon, 14, 0);
    lv_obj_set_style_bg_color(icon, lv_color_hex(0x2A3318), 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_right(icon, 12, 0);
    ui_icon(icon, &ui_ico_sun, 24, COL_LIME);
    lv_obj_center(lv_obj_get_child(icon, 0));

    txt = lv_obj_create(head);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    ui_label(txt, "Brightness", &ui_font_sg_16, COL_INK);
    ui_label(txt, "Display intensity", &ui_font_dm_14, COL_MUTED);
    s_bright_lab = ui_label(head, "80%", &ui_font_sg_16, COL_LIME);

    s_slider = lv_slider_create(range);
    lv_obj_set_width(s_slider, lv_pct(100));
    lv_obj_set_style_margin_top(s_slider, 16, 0);
    lv_slider_set_range(s_slider, 20, 100);
    lv_slider_set_value(s_slider, (int32_t)(panel != NULL ? panel->attr.panel.backlight_pct : 80),
            LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_slider, ui_col(0x45483F), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_slider, ui_col(COL_LIME), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_slider, ui_col(COL_FACE), LV_PART_KNOB);
    lv_obj_set_style_border_width(s_slider, 4, LV_PART_KNOB);
    lv_obj_set_style_border_color(s_slider, ui_col(COL_LIME), LV_PART_KNOB);
    lv_obj_add_event_cb(s_slider, on_bright, LV_EVENT_VALUE_CHANGED, NULL);

    setting_row(list, &ui_ico_wifi, "Wi-Fi",
            panel != NULL ? panel->attr.panel.wifi_ssid : "",
            (panel != NULL && panel->attr.panel.wifi_on) ? "Connected" : "Off",
            &s_wifi_sub);
    setting_row(list, &ui_ico_moon, "Sleep display", "After 10 minutes", NULL, NULL);
    setting_row(list, &ui_ico_settings, "Panel info", "ESP32-S3 · v1.0", NULL, NULL);

    s_seq = 0;
    poll_settings();
}

static void poll_settings(void)
{
    deck_snapshot_t snap;
    char buf[8];

    const deck_obj_t *panel;

    deck_get(&snap);
    panel = deck_snap_type(&snap, DECK_TYPE_PANEL);
    if (s_bright_lab == NULL || panel == NULL || snap.seq == s_seq) {
        return;
    }
    s_seq = snap.seq;
    snprintf(buf, sizeof(buf), "%u%%", panel->attr.panel.backlight_pct);
    lv_label_set_text(s_bright_lab, buf);
    if (s_wifi_sub != NULL) {
        lv_label_set_text(s_wifi_sub, panel->attr.panel.wifi_ssid);
    }
    if (lv_slider_is_dragged(s_slider) == false) {
        lv_slider_set_value(s_slider, (int32_t)panel->attr.panel.backlight_pct, LV_ANIM_OFF);
    }
}

static void exit_settings(void)
{
    s_bright_lab = NULL;
    s_slider = NULL;
    s_wifi_sub = NULL;
}

void scr_settings_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_SETTINGS,
        .on_entry = enter_settings,
        .on_do = poll_settings,
        .on_exit = exit_settings,
    };
    ui_scr_reg(&ops);
}
