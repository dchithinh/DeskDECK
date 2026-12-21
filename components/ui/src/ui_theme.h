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

/* Voyage theme (figma index.css "Voyage theme" tokens). */
#define COL_V_PARCH     0xFFF9E6
#define COL_V_PARCH_2   0xEDDBB6
#define COL_V_PAPER     0xF3EAD4
#define COL_V_ROPE      0xAE8551
#define COL_V_ROPE_DK   0x9B7146
#define COL_V_BRASS     0xC99642
#define COL_V_BRASS_HI  0xF1CF7A
#define COL_V_NAVY      0x145F79
#define COL_V_DEEP      0x183F52
#define COL_V_NIGHT     0x0E3550
#define COL_V_CORAL     0xD65B42
#define COL_V_CORAL_DK  0xA8432F
#define COL_V_RUST      0xA8543E
#define COL_V_MUTED     0x6B7F80
#define COL_V_CREAM     0xFFF6DF
#define COL_V_SEA_LT    0xD7EBE6
#define COL_V_ISLE      0xEFE3C3
#define COL_V_ISLE_EDGE 0xB9A26F
#define COL_V_GREEN     0x9CCF8F
#define COL_V_GREEN_DK  0x4F7D43

static inline lv_color_t ui_col(uint32_t hex)
{
    return lv_color_hex(hex);
}

void ui_strip(lv_obj_t *obj);
void ui_clickable(lv_obj_t *obj);
void ui_style_card(lv_obj_t *obj);
void ui_style_keyboard(lv_obj_t *kb);
void ui_style_textarea(lv_obj_t *ta);
void ui_style_keyboard_voyage(lv_obj_t *kb);
void ui_style_primary_button(lv_obj_t *btn);
void ui_style_outline_button(lv_obj_t *btn);
void ui_style_crew_button(lv_obj_t *btn);

/* Voyage theme primitives. Use these on every voyage-styled screen so a control looks the
   same everywhere (figma: plank card, coral plank button, parchment button, brass medal,
   brass porthole, navy plaque, brass switch, rust section label). */
void ui_voyage_backdrop(lv_obj_t *root);
void ui_voyage_backdrop_remove(lv_obj_t *root);
void ui_style_plank(lv_obj_t *obj);
void ui_style_coral_button(lv_obj_t *btn);
void ui_style_parch_button(lv_obj_t *btn);
void ui_style_brass_medal(lv_obj_t *obj);
void ui_style_porthole(lv_obj_t *btn);
void ui_style_navy_plaque(lv_obj_t *obj);
void ui_style_voyage_switch(lv_obj_t *track, lv_obj_t *knob, bool on);
lv_obj_t *ui_voyage_section(lv_obj_t *parent, const char *text);
lv_obj_t *ui_voyage_caps(lv_obj_t *parent, const char *text, uint32_t col);

#endif
