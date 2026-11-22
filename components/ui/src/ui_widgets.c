#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_theme.h"

static bool s_wipe;

static void on_back_home(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_HOME);
}

static void anim_screen(void *var, int32_t v)
{
    lv_obj_t *o = var;
    lv_obj_set_style_opa(o, (lv_opa_t)((v * 255) / 256), 0);
    if (s_wipe) {
        lv_obj_set_style_translate_x(o, (40 * (256 - v)) / 256, 0);
        lv_obj_set_style_translate_y(o, 0, 0);
        lv_obj_set_style_transform_scale(o, 256, 0);
    } else {
        lv_obj_set_style_translate_x(o, 0, 0);
        lv_obj_set_style_translate_y(o, (14 * (256 - v)) / 256, 0);
        lv_obj_set_style_transform_scale(o, 252 + (4 * v) / 256, 0);
    }
}

lv_obj_t *ui_label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t col)
{
    lv_obj_t *lab = lv_label_create(parent);
    lv_obj_set_clickable(lab, false);
    lv_obj_set_style_text_font(lab, font, 0);
    lv_obj_set_style_text_color(lab, ui_col(col), 0);
    lv_obj_set_style_text_line_space(lab, 4, 0);
    lv_label_set_text(lab, text);
    return lab;
}

void ui_anim_in(lv_obj_t *obj, bool detail)
{
    lv_anim_t a;

    if (obj == NULL) {
        return;
    }
    s_wipe = detail;
    lv_obj_set_style_transform_pivot_x(obj, 240, 0);
    lv_obj_set_style_transform_pivot_y(obj, 200, 0);
    lv_obj_set_style_opa(obj, LV_OPA_0, 0);
    if (detail) {
        lv_obj_set_style_translate_x(obj, 40, 0);
        lv_obj_set_style_translate_y(obj, 0, 0);
        lv_obj_set_style_transform_scale(obj, 256, 0);
    } else {
        lv_obj_set_style_translate_x(obj, 0, 0);
        lv_obj_set_style_translate_y(obj, 14, 0);
        lv_obj_set_style_transform_scale(obj, 252, 0);
    }
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, 0, 256);
    lv_anim_set_duration(&a, detail ? 520 : 420);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&a, anim_screen);
    lv_anim_start(&a);
}

const lv_image_dsc_t *ui_weather_kind_icon(weather_kind_t kind, bool live)
{
    if (!live) {
        return &ui_ico_cloud;
    }
    switch (kind) {
    case WEATHER_KIND_SUN:
        return &ui_ico_sun;
    case WEATHER_KIND_RAIN:
        return &ui_ico_rain;
    case WEATHER_KIND_STORM:
        return &ui_ico_storm;
    case WEATHER_KIND_SNOW:
        return &ui_ico_snow;
    case WEATHER_KIND_CLOUD:
    default:
        return &ui_ico_cloud;
    }
}

lv_obj_t *ui_icon(lv_obj_t *parent, const lv_image_dsc_t *src, int32_t size, uint32_t col)
{
    lv_obj_t *img = lv_image_create(parent);

    lv_obj_set_clickable(img, false);
    lv_image_set_src(img, src);
    lv_obj_set_size(img, size, size);
    lv_image_set_inner_align(img, LV_IMAGE_ALIGN_STRETCH);
    lv_obj_set_style_image_recolor(img, ui_col(col), 0);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    return img;
}

lv_obj_t *ui_icon_btn(lv_obj_t *parent, const lv_image_dsc_t *src, lv_event_cb_t cb, void *user)
{
    lv_obj_t *btn = lv_button_create(parent);
    lv_obj_t *img;

    ui_strip(btn);
    ui_clickable(btn);
    ui_style_card(btn);
    lv_obj_set_size(btn, 39, 39);
    lv_obj_set_style_radius(btn, 13, 0);
    img = ui_icon(btn, src, 24, COL_INK);
    lv_obj_center(img);
    if (cb != NULL) {
        lv_obj_add_event_cb(btn, cb, LV_EVENT_SHORT_CLICKED, user);
    }
    return btn;
}

lv_obj_t *ui_title_bar_back(lv_obj_t *parent, const char *eyebrow, const char *title,
                            lv_event_cb_t back_cb)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_t *mid;
    lv_obj_t *spacer;

    ui_strip(bar);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_height(bar, 48);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    (void)ui_icon_btn(bar, &ui_ico_back, back_cb != NULL ? back_cb : on_back_home, NULL);

    mid = lv_obj_create(bar);
    ui_strip(mid);
    lv_obj_set_flex_grow(mid, 1);
    lv_obj_set_height(mid, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(mid, 3, 0);
    {
        lv_obj_t *eye = ui_label(mid, eyebrow, &ui_font_dm_11, COL_MUTED);
        lv_obj_set_style_text_letter_space(eye, 1, 0);
        ui_label(mid, title, &ui_font_sg_22, COL_INK);
    }

    spacer = lv_obj_create(bar);
    ui_strip(spacer);
    lv_obj_set_size(spacer, 39, 39);
    return bar;
}

lv_obj_t *ui_title_bar_action(lv_obj_t *parent, const char *eyebrow, const char *title,
                              lv_event_cb_t back_cb, const lv_image_dsc_t *right_ico,
                              lv_event_cb_t right_cb)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_t *mid;

    ui_strip(bar);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_height(bar, 48);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    (void)ui_icon_btn(bar, &ui_ico_back, back_cb != NULL ? back_cb : on_back_home, NULL);

    mid = lv_obj_create(bar);
    ui_strip(mid);
    lv_obj_set_flex_grow(mid, 1);
    lv_obj_set_height(mid, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(mid, 3, 0);
    {
        lv_obj_t *eye = ui_label(mid, eyebrow, &ui_font_dm_11, COL_MUTED);
        lv_obj_set_style_text_letter_space(eye, 1, 0);
        ui_label(mid, title, &ui_font_sg_22, COL_INK);
    }

    if (right_ico != NULL) {
        (void)ui_icon_btn(bar, right_ico, right_cb, NULL);
    } else {
        lv_obj_t *spacer = lv_obj_create(bar);
        ui_strip(spacer);
        lv_obj_set_size(spacer, 39, 39);
    }
    return bar;
}

lv_obj_t *ui_title_bar(lv_obj_t *parent, const char *eyebrow, const char *title)
{
    return ui_title_bar_back(parent, eyebrow, title, on_back_home);
}
