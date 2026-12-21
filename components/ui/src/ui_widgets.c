#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_theme.h"
#include "ui_focus_art.h"
#include "ui_weather_art.h"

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

/* ---- title bars --------------------------------------------------------------------------
   No buttons in the title bar (figma): back is a swipe from the left edge, and screens with
   settings open them from the title itself. Every title bar creates a hidden "back" object
   that carries the back action, and registers it for the swipe. */
static lv_obj_t *make_bar(lv_obj_t *parent, int32_t h, lv_event_cb_t back_cb)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_t *back;

    ui_strip(bar);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_height(bar, h);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_overflow_visible(bar, true);

    back = lv_obj_create(bar);
    ui_strip(back);
    lv_obj_set_size(back, 0, 0);
    lv_obj_set_hidden(back, true);
    lv_obj_set_ignore_layout(back, true);
    lv_obj_add_event_cb(back, back_cb != NULL ? back_cb : on_back_home, LV_EVENT_SHORT_CLICKED, NULL);
    ui_back_register(back);
    return bar;
}

static void on_title_press(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED) {
        lv_obj_set_style_translate_y(btn, 2, 0);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        lv_obj_set_style_translate_y(btn, 0, 0);
    }
}

/* Dark-theme title: eyebrow over title, centred. With right_cb the title becomes a button
   with a small icon after it (no separate round buttons). */
lv_obj_t *ui_title_bar_action(lv_obj_t *parent, const char *eyebrow, const char *title,
                              lv_event_cb_t back_cb, const lv_image_dsc_t *right_ico,
                              lv_event_cb_t right_cb)
{
    lv_obj_t *bar = make_bar(parent, 48, back_cb);
    lv_obj_t *eye;
    lv_obj_t *row;

    lv_obj_set_style_pad_row(bar, 3, 0);
    eye = ui_label(bar, eyebrow, &ui_font_dm_11, COL_MUTED);
    lv_obj_set_style_text_letter_space(eye, 1, 0);
    if (right_cb == NULL) {
        ui_label(bar, title, &ui_font_sg_22, COL_INK);
        return bar;
    }
    row = lv_button_create(bar);
    ui_strip(row);
    ui_clickable(row);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 7, 0);
    lv_obj_set_ext_click_area(row, 10);
    ui_label(row, title, &ui_font_sg_22, COL_INK);
    (void)ui_icon(row, right_ico != NULL ? right_ico : &ui_ico_settings, 16, COL_MUTED);
    lv_obj_add_event_cb(row, right_cb, LV_EVENT_SHORT_CLICKED, NULL);
    lv_obj_add_event_cb(row, on_title_press, LV_EVENT_ALL, NULL);
    return bar;
}

lv_obj_t *ui_title_bar_back(lv_obj_t *parent, const char *eyebrow, const char *title,
                            lv_event_cb_t back_cb)
{
    return ui_title_bar_action(parent, eyebrow, title, back_cb, NULL, NULL);
}

lv_obj_t *ui_title_bar(lv_obj_t *parent, const char *eyebrow, const char *title)
{
    return ui_title_bar_back(parent, eyebrow, title, on_back_home);
}

/* ---- voyage ribbon ----------------------------------------------------------------------
   Parchment ribbon banner with swallow-tail ends (figma .title-bar h1). With settings_cb the
   ribbon is a button with a small ship's helm inside it (figma .ribbon-button + Helm). */
static void helm_rot_cb(void *var, int32_t v)
{
    lv_image_set_rotation(var, v);
}

static void on_ribbon_press(lv_event_t *e)
{
    lv_obj_t *wrap = lv_event_get_current_target(e);
    lv_obj_t *helm = lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);
    lv_anim_t a;
    int32_t to;

    if (code == LV_EVENT_PRESSED) {
        to = 450;
        lv_obj_set_style_translate_y(wrap, 2, 0);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        to = 0;
        lv_obj_set_style_translate_y(wrap, 0, 0);
    } else {
        return;
    }
    if (helm == NULL) {
        return;
    }
    lv_anim_delete(helm, helm_rot_cb);
    lv_anim_init(&a);
    lv_anim_set_var(&a, helm);
    lv_anim_set_values(&a, lv_image_get_rotation(helm), to);
    lv_anim_set_duration(&a, 350);
    lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
    lv_anim_set_exec_cb(&a, helm_rot_cb);
    lv_anim_start(&a);
}

static lv_obj_t *voyage_ribbon(lv_obj_t *parent, const char *title, lv_event_cb_t settings_cb,
                               bool ink)
{
    lv_obj_t *wrap = lv_obj_create(parent);
    lv_obj_t *ribbon;
    lv_obj_t *lab;
    lv_obj_t *tail;
    lv_obj_t *tail_r;
    lv_obj_t *helm = NULL;

    /* tails sit behind the ribbon: the wrapper holds them first, then the ribbon on top */
    ui_strip(wrap);
    lv_obj_set_size(wrap, LV_SIZE_CONTENT, 38);
    lv_obj_set_overflow_visible(wrap, true);
    lv_obj_set_style_pad_right(wrap, 12, 0);
    tail = lv_image_create(wrap);
    lv_image_set_src(tail, &ui_wx_tail_l);
    lv_obj_set_floating(tail, true);
    lv_obj_align(tail, LV_ALIGN_TOP_LEFT, 0, 5);
    tail_r = lv_image_create(wrap);
    lv_image_set_src(tail_r, &ui_wx_tail_r);
    lv_obj_set_floating(tail_r, true);
    lv_obj_align(tail_r, LV_ALIGN_TOP_RIGHT, 12, 5);

    ribbon = lv_obj_create(wrap);
    ui_strip(ribbon);
    lv_obj_set_clickable(ribbon, false);
    lv_obj_set_size(ribbon, LV_SIZE_CONTENT, 33);
    lv_obj_set_pos(ribbon, 12, 0);
    lv_obj_set_style_pad_left(ribbon, 26, 0);
    lv_obj_set_style_pad_right(ribbon, settings_cb != NULL ? 16 : 26, 0);
    lv_obj_set_flex_flow(ribbon, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ribbon, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(ribbon, 6, 0);
    lv_obj_set_style_bg_color(ribbon, ui_col(0xFFFAEA), 0);
    lv_obj_set_style_bg_grad_color(ribbon, ui_col(0xEFDFB9), 0);
    lv_obj_set_style_bg_grad_dir(ribbon, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(ribbon, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ribbon, 2, 0);
    lv_obj_set_style_border_side(ribbon, LV_BORDER_SIDE_TOP | LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_shadow_width(ribbon, 1, 0);
    lv_obj_set_style_shadow_spread(ribbon, 0, 0);
    if (ink) {
        /* figma .city-screen .title-bar h1: ink edges and a hard ink shadow */
        lv_obj_set_style_border_color(ribbon, ui_col(0x142536), 0);
        lv_obj_set_style_shadow_offset_x(ribbon, 3, 0);
        lv_obj_set_style_shadow_offset_y(ribbon, 3, 0);
        lv_obj_set_style_shadow_color(ribbon, ui_col(0x142536), 0);
        lv_obj_set_style_shadow_opa(ribbon, LV_OPA_COVER, 0);
    } else {
        lv_obj_set_style_border_color(ribbon, ui_col(COL_V_ROPE), 0);
        lv_obj_set_style_shadow_offset_y(ribbon, 3, 0);
        lv_obj_set_style_shadow_color(ribbon, ui_col(COL_V_ROPE_DK), 0);
        lv_obj_set_style_shadow_opa(ribbon, (lv_opa_t)90, 0);
    }
    lab = ui_label(ribbon, title, &ui_font_fredoka_19, COL_V_DEEP);
    lv_obj_set_style_text_letter_space(lab, 0, 0);
    if (settings_cb != NULL) {
        helm = lv_image_create(ribbon);
        lv_obj_set_clickable(helm, false);
        lv_image_set_src(helm, &ui_wx_helm);
        lv_image_set_pivot(helm, 9, 9);
        lv_image_set_antialias(helm, true);
        ui_clickable(wrap);
        lv_obj_set_ext_click_area(wrap, 6);
        lv_obj_add_event_cb(wrap, settings_cb, LV_EVENT_SHORT_CLICKED, NULL);
        lv_obj_add_event_cb(wrap, on_ribbon_press, LV_EVENT_ALL, helm);
    } else {
        lv_obj_set_clickable(wrap, false);
    }
    return wrap;
}

/* Voyage title: rust caps eyebrow over the ribbon. right_ico is ignored: a screen with
   settings (right_cb) gets the helm inside its ribbon. */
lv_obj_t *ui_title_bar_voyage(lv_obj_t *parent, const char *eyebrow, const char *title,
                              lv_event_cb_t back_cb, const lv_image_dsc_t *right_ico,
                              lv_event_cb_t right_cb)
{
    lv_obj_t *bar = make_bar(parent, 56, back_cb);

    (void)right_ico;
    lv_obj_set_style_pad_row(bar, 3, 0);
    (void)ui_voyage_caps(bar, eyebrow, COL_V_RUST);
    (void)voyage_ribbon(bar, title, right_cb, false);
    return bar;
}

/* Lookout title (Weather and City): the eyebrow is a parchment tag with an ink outline and a
   hard shadow, tilted -2 degrees (figma .wx-title span); ink=true gives the ribbon ink edges. */
lv_obj_t *ui_title_bar_lookout(lv_obj_t *parent, const char *eyebrow, const char *title,
                               lv_event_cb_t back_cb, lv_event_cb_t settings_cb, bool ink)
{
    lv_obj_t *bar = make_bar(parent, 56, back_cb);
    lv_obj_t *tag;
    lv_obj_t *lab;

    lv_obj_set_style_pad_row(bar, 1, 0);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    tag = lv_obj_create(bar);
    ui_strip(tag);
    lv_obj_set_clickable(tag, false);
    lv_obj_set_size(tag, LV_SIZE_CONTENT, 23);
    lv_obj_set_style_pad_hor(tag, 10, 0);
    lv_obj_set_style_bg_color(tag, ui_col(0xFFF3CF), 0);
    lv_obj_set_style_bg_opa(tag, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(tag, 2, 0);
    lv_obj_set_style_border_color(tag, ui_col(0x142536), 0);
    lv_obj_set_style_radius(tag, 6, 0);
    lv_obj_set_style_shadow_width(tag, 1, 0);
    lv_obj_set_style_shadow_offset_x(tag, 2, 0);
    lv_obj_set_style_shadow_offset_y(tag, 2, 0);
    lv_obj_set_style_shadow_color(tag, ui_col(0x142536), 0);
    lv_obj_set_style_shadow_opa(tag, LV_OPA_COVER, 0);
    lv_obj_set_style_transform_rotation(tag, -20, 0);
    lab = ui_voyage_caps(tag, eyebrow, 0x142536);
    lv_obj_center(lab);
    lv_obj_update_layout(tag);
    lv_obj_set_style_transform_pivot_x(tag, lv_obj_get_width(tag) / 2, 0);
    lv_obj_set_style_transform_pivot_y(tag, 12, 0);
    (void)voyage_ribbon(bar, title, settings_cb, ink);
    return bar;
}
