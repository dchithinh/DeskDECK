#include "ui_priv.h"

#include "deck/deck.h"
#include "ui_theme.h"

#include <stdio.h>

static lv_obj_t *s_content;
static lv_obj_t *s_bar;
static lv_obj_t *s_clock;
static lv_obj_t *s_wifi;
static lv_obj_t *s_batt;
static lv_obj_t *s_batt_fill;
static uint32_t s_seq;
static deck_id_t s_id_settings;

lv_obj_t *ui_content(void)
{
    return s_content;
}

void ui_chrome_create(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_t *bar;
    lv_obj_t *right;

    lv_obj_set_style_bg_color(scr, ui_col(COL_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_scroll_dir(scr, LV_DIR_NONE);
    lv_obj_set_scrollable(scr, false);
    lv_obj_set_overflow_visible(scr, true);

    bar = lv_obj_create(scr);
    s_bar = bar;
    ui_strip(bar);
    lv_obj_set_size(bar, 480, 40);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(bar, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(bar, ui_col(0x3A4028), 0);
    lv_obj_set_style_pad_hor(bar, 23, 0);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    s_clock = ui_label(bar, "--:--", &ui_font_sg_12, COL_INK);
    lv_obj_set_style_text_letter_space(s_clock, 1, 0);

    right = lv_obj_create(bar);
    ui_strip(right);
    lv_obj_set_size(right, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(right, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(right, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(right, 8, 0);
    s_wifi = ui_icon(right, &ui_ico_wifi, 17, COL_INK);
    lv_obj_set_hidden(s_wifi, true);
    s_batt = lv_obj_create(right);
    ui_strip(s_batt);
    lv_obj_set_size(s_batt, 20, 10);
    lv_obj_set_style_border_width(s_batt, 2, 0);
    lv_obj_set_style_border_color(s_batt, ui_col(COL_INK), 0);
    lv_obj_set_style_radius(s_batt, 3, 0);
    lv_obj_set_style_pad_all(s_batt, 1, 0);
    s_batt_fill = lv_obj_create(s_batt);
    ui_strip(s_batt_fill);
    lv_obj_set_size(s_batt_fill, 12, 4);
    lv_obj_set_style_bg_opa(s_batt_fill, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_batt_fill, ui_col(COL_LIME), 0);
    lv_obj_set_style_radius(s_batt_fill, 1, 0);
    lv_obj_align(s_batt_fill, LV_ALIGN_LEFT_MID, 0, 0);

    s_content = lv_obj_create(scr);
    ui_strip(s_content);
    lv_obj_set_size(s_content, 480, 440);
    lv_obj_align(s_content, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_set_style_pad_hor(s_content, 22, 0);
    lv_obj_set_style_pad_top(s_content, 8, 0);
    lv_obj_set_style_pad_bottom(s_content, 18, 0);
    lv_obj_set_flex_flow(s_content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(s_content, LV_DIR_NONE);
    lv_obj_set_scrollable(s_content, false);
    lv_obj_set_clickable(s_content, false);
    lv_obj_set_overflow_visible(s_content, true);
    lv_obj_set_style_clip_corner(s_content, false, 0);
    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    s_seq = 0;
}

void ui_chrome_set_idle(bool idle)
{
    if (s_bar == NULL || s_content == NULL) {
        return;
    }
    if (idle) {
        lv_obj_add_flag(s_bar, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_size(s_content, 480, 480);
        lv_obj_align(s_content, LV_ALIGN_TOP_MID, 0, 0);
        lv_obj_set_style_pad_top(s_content, 24, 0);
        lv_obj_set_style_pad_bottom(s_content, 24, 0);
    } else {
        lv_obj_remove_flag(s_bar, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_size(s_content, 480, 440);
        lv_obj_align(s_content, LV_ALIGN_TOP_MID, 0, 40);
        lv_obj_set_style_pad_top(s_content, 8, 0);
        lv_obj_set_style_pad_bottom(s_content, 18, 0);
    }
}

void ui_chrome_paint(void)
{
    deck_obj_t set;
    char buf[8];

    if (s_clock == NULL || !deck_get_obj(s_id_settings, &set) || set.seq == s_seq) {
        return;
    }
    s_seq = set.seq;
    if (set.attr.settings.time.hour > 23) {
        lv_label_set_text(s_clock, "--:--");
    } else {
        snprintf(buf, sizeof(buf), "%02u:%02u", set.attr.settings.time.hour,
                 set.attr.settings.time.minute);
        lv_label_set_text(s_clock, buf);
    }
    lv_obj_set_hidden(s_wifi, set.attr.settings.wifi.state != DECK_WIFI_STATE_CONNECTED);
    lv_obj_set_style_image_recolor(s_wifi, ui_col(COL_LIME), 0);
    if (s_batt_fill != NULL) {
        int32_t w = (int32_t)((14u * set.attr.settings.battery.pct) / 100u);
        if (w < 2) {
            w = 2;
        }
        lv_obj_set_width(s_batt_fill, w);
    }
}
