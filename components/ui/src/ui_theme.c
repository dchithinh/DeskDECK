#include "ui_theme.h"

void ui_strip(lv_obj_t *obj)
{
    if (obj == NULL) {
        return;
    }
    lv_obj_remove_style_all(obj);
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
}

void ui_clickable(lv_obj_t *obj)
{
    if (obj == NULL) {
        return;
    }
    lv_obj_set_clickable(obj, true);
    lv_obj_set_style_transform_pivot_x(obj, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(obj, LV_PCT(50), 0);
    lv_obj_set_style_transform_scale(obj, 241, LV_STATE_PRESSED);
    lv_obj_set_style_opa(obj, (lv_opa_t)220, LV_STATE_PRESSED);
}

void ui_style_card(lv_obj_t *obj)
{
    lv_obj_set_style_bg_color(obj, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(obj, ui_col(COL_LINE), 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_radius(obj, 21, 0);
}

void ui_style_keyboard(lv_obj_t *kb)
{
    if (kb == NULL) {
        return;
    }
    lv_obj_set_style_bg_color(kb, ui_col(COL_BG), 0);
    lv_obj_set_style_bg_opa(kb, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(kb, 1, 0);
    lv_obj_set_style_border_side(kb, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_color(kb, ui_col(COL_LINE), 0);
    lv_obj_set_style_pad_all(kb, 6, 0);
    lv_obj_set_style_pad_gap(kb, 5, 0);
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
    lv_obj_set_style_transform_scale(kb, 246, LV_PART_ITEMS | LV_STATE_PRESSED);
}

void ui_style_textarea(lv_obj_t *ta)
{
    if (ta == NULL) {
        return;
    }
    lv_obj_set_height(ta, 43);
    lv_obj_set_style_bg_color(ta, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(ta, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ta, 1, 0);
    lv_obj_set_style_border_color(ta, ui_col(COL_LINE), 0);
    lv_obj_set_style_border_opa(ta, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(ta, 14, 0);
    lv_obj_set_style_pad_hor(ta, 14, 0);
    lv_obj_set_style_text_font(ta, &ui_font_dm_14, 0);
    lv_obj_set_style_text_color(ta, ui_col(COL_INK), 0);
    lv_obj_set_style_text_color(ta, ui_col(COL_MUTED), LV_PART_TEXTAREA_PLACEHOLDER);
    /* The default theme draws a dark caret that disappears on the dark card. Only the
       focused box draws it, so keep the caret style scoped to LV_STATE_FOCUSED. */
    lv_obj_set_style_border_width(ta, 0, LV_PART_CURSOR);
    lv_obj_set_style_border_width(ta, 2, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_side(ta, LV_BORDER_SIDE_LEFT, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(ta, ui_col(COL_INK), LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(ta, LV_OPA_COVER, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_pad_left(ta, 0, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(ta, LV_OPA_TRANSP, LV_PART_CURSOR | LV_STATE_FOCUSED);
}

void ui_style_primary_button(lv_obj_t *btn)
{
    if (btn == NULL) {
        return;
    }
    lv_obj_set_style_radius(btn, 15, 0);
    lv_obj_set_style_bg_color(btn, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xC4E55C), LV_STATE_PRESSED);
    lv_obj_set_style_opa(btn, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_transform_scale(btn, 246, LV_STATE_PRESSED);
}

void ui_style_outline_button(lv_obj_t *btn)
{
    if (btn == NULL) {
        return;
    }
    lv_obj_set_style_radius(btn, 15, 0);
    lv_obj_set_style_bg_color(btn, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, ui_col(COL_LINE), 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x22261D), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x3E4627), LV_STATE_PRESSED);
    lv_obj_set_style_opa(btn, (lv_opa_t)180, LV_STATE_DISABLED);
}
