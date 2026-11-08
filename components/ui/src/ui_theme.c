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
    if (obj != NULL) {
        lv_obj_set_clickable(obj, true);
    }
}

void ui_style_card(lv_obj_t *obj)
{
    lv_obj_set_style_bg_color(obj, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(obj, ui_col(COL_LINE), 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_radius(obj, 21, 0);
}
