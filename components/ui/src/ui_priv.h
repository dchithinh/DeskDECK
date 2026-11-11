#ifndef UI_PRIV_H
#define UI_PRIV_H

#include "lvgl.h"
#include "ui_icons.h"

lv_obj_t *ui_content(void);
void ui_chrome_create(void);
void ui_chrome_paint(void);

lv_obj_t *ui_title_bar(lv_obj_t *parent, const char *eyebrow, const char *title);
lv_obj_t *ui_title_bar_back(lv_obj_t *parent, const char *eyebrow, const char *title,
                            lv_event_cb_t back_cb);
lv_obj_t *ui_title_bar_action(lv_obj_t *parent, const char *eyebrow, const char *title,
                              lv_event_cb_t back_cb, const lv_image_dsc_t *right_ico,
                              lv_event_cb_t right_cb);
lv_obj_t *ui_icon(lv_obj_t *parent, const lv_image_dsc_t *src, int32_t size, uint32_t col);
lv_obj_t *ui_icon_btn(lv_obj_t *parent, const lv_image_dsc_t *src, lv_event_cb_t cb, void *user);
lv_obj_t *ui_label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t col);
void ui_anim_in(lv_obj_t *obj, bool detail);

#endif
