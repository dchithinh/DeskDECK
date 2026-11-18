#ifndef UI_THEME_H
#define UI_THEME_H

#include "lvgl.h"
#include "ui_fonts.h"

#define COL_BG 0x1C1E1A
#define COL_INK 0xF5F6F2
#define COL_MUTED 0x8E9289
#define COL_CARD 0x252722
#define COL_LIME 0xD6F66F
#define COL_LIME_INK 0x20231B
#define COL_LINE 0x2E302C
#define COL_ICON_BG 0x292C27
#define COL_FACE 0x20221E
#define COL_TRACK 0x3A3D35

static inline lv_color_t ui_col(uint32_t hex)
{
    return lv_color_hex(hex);
}

void ui_strip(lv_obj_t *obj);
void ui_clickable(lv_obj_t *obj);
void ui_style_card(lv_obj_t *obj);
void ui_style_keyboard(lv_obj_t *kb);
void ui_style_textarea(lv_obj_t *ta);
void ui_style_primary_button(lv_obj_t *btn);
void ui_style_outline_button(lv_obj_t *btn);

#endif
