#ifndef UI_PRIV_H
#define UI_PRIV_H

#include "lvgl.h"
#include "ui_icons.h"
#include "weather/weather.h"

/* Global UI tick: drives every screen's poll, the status bar, and sleep.
   Camera video is on its own faster timer (see ui_camera_timer_period). */
#define UI_TICK_PERIOD_MS 200
/* fast enough that a quick tap is never missed */
#define UI_TOUCH_SOUND_MS 20

lv_obj_t *ui_content(void);
void ui_chrome_create(void);
void ui_chrome_paint(void);
void ui_chrome_set_idle(bool idle);

lv_obj_t *ui_title_bar(lv_obj_t *parent, const char *eyebrow, const char *title);
lv_obj_t *ui_title_bar_back(lv_obj_t *parent, const char *eyebrow, const char *title,
                            lv_event_cb_t back_cb);
lv_obj_t *ui_title_bar_action(lv_obj_t *parent, const char *eyebrow, const char *title,
                              lv_event_cb_t back_cb, const lv_image_dsc_t *right_ico,
                              lv_event_cb_t right_cb);
lv_obj_t *ui_title_bar_voyage(lv_obj_t *parent, const char *eyebrow, const char *title,
                              lv_event_cb_t back_cb, const lv_image_dsc_t *right_ico,
                              lv_event_cb_t right_cb);
lv_obj_t *ui_title_bar_lookout(lv_obj_t *parent, const char *eyebrow, const char *title,
                               lv_event_cb_t back_cb, lv_event_cb_t settings_cb, bool ink);
lv_obj_t *ui_icon(lv_obj_t *parent, const lv_image_dsc_t *src, int32_t size, uint32_t col);
const lv_image_dsc_t *ui_weather_kind_icon(weather_kind_t kind, bool live);
lv_obj_t *ui_icon_btn(lv_obj_t *parent, const lv_image_dsc_t *src, lv_event_cb_t cb, void *user);
lv_obj_t *ui_label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t col);
void ui_anim_in(lv_obj_t *obj, bool detail);

/* Swipe back: a title bar registers the object that goes back (it receives
   LV_EVENT_SHORT_CLICKED); a screen can turn the gesture off while an overlay is up. */
void ui_back_register(lv_obj_t *holder);
void ui_swipe_enable(bool enable);

#ifdef UI_SIM
/* Swipe back as if dragged dx px from the left edge and released (false if not possible). */
bool ui_test_swipe_back(int32_t dx);
bool ui_test_swipe_drag(int32_t dx);
void ui_test_swipe_release(void);
lv_obj_t *ui_test_back_obj(void);
uint8_t ui_test_back_depth(void);
/* Test seams: the periods the UI actually created, without reaching into LVGL. */
uint32_t ui_test_tick_period(void);
uint32_t ui_test_camera_period(void);
#endif

#endif
