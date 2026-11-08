#include "ui_scr.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stddef.h>
#include <stdio.h>

typedef void (*tile_cmd_t)(void);

typedef struct {
    const char *title;
    const lv_image_dsc_t *ico;
    uint32_t tint;
    sm_event_t event;
    tile_cmd_t cmd;
    bool badge;
    bool light_dot;
    bool fan_dot;
    bool outline;
    bool lime;
} ui_tile_desc_t;

static const ui_tile_desc_t s_page0[] = {
    { "Focus", &ui_ico_focus, COL_LIME, EVENT_OPEN_FOCUS, NULL, false, false, false, false, true },
    { "My room", &ui_ico_home, 0x8EC8FF, EVENT_OPEN_ROOM, NULL, true, false, false, false, false },
    { "Sounds", &ui_ico_music, 0xF3A6C8, EVENT_OPEN_MUSIC, NULL, false, false, false, false, false },
    { "Settings", &ui_ico_settings, 0xC5C8BE, EVENT_OPEN_SETTINGS, NULL, false, false, false, false, false },
    { "Timer", &ui_ico_clock, 0xF0A35E, EVENT_OPEN_FOCUS, NULL, false, false, false, false, false },
    { "Evening", &ui_ico_moon, 0xC9B6FF, EVENT_NONE, deck_apply_evening, false, false, false, false, false },
    { "Weather", &ui_ico_sun, 0xF5D76E, EVENT_OPEN_ROOM, NULL, false, false, false, false, false },
};

static const ui_tile_desc_t s_page1[] = {
    { "Desk light", &ui_ico_bulb, 0xF5D76E, EVENT_NONE, deck_toggle_lights, false, true, false, false, false },
    { "Air flow", &ui_ico_fan, 0x8EC8FF, EVENT_NONE, deck_toggle_fan, false, false, true, false, false },
    { "Climate", &ui_ico_thermometer, 0x9EE7C7, EVENT_OPEN_ROOM, NULL, false, false, false, false, false },
    { "Radio", &ui_ico_play, 0xF3A6C8, EVENT_OPEN_MUSIC, NULL, false, false, false, false, false },
    { "Scenes", &ui_ico_spark, 0xC9B6FF, EVENT_OPEN_ADD, NULL, false, false, false, false, false },
    { "Display", &ui_ico_sun, 0xF0A35E, EVENT_OPEN_SETTINGS, NULL, false, false, false, false, false },
    { "Tasks", &ui_ico_check, 0xF3A6C8, EVENT_OPEN_FOCUS, NULL, false, false, false, false, false },
    { "New app", &ui_ico_plus, 0xA5AA9F, EVENT_OPEN_ADD, NULL, false, false, false, true, false },
};

static lv_obj_t *s_greet;
static lv_obj_t *s_weather;
static lv_obj_t *s_badge;
static lv_obj_t *s_light_dot;
static lv_obj_t *s_fan_dot;
static uint32_t s_seq;

static void poll_home(void);

static void on_tile(lv_event_t *e)
{
    const ui_tile_desc_t *d = lv_event_get_user_data(e);

    if (d == NULL) {
        return;
    }
    if (d->cmd != NULL) {
        d->cmd();
    }
    if (d->event != EVENT_NONE) {
        ui_sm_post(d->event);
    }
}

static lv_obj_t *make_tile(lv_obj_t *page, const ui_tile_desc_t *d)
{
    lv_obj_t *btn = lv_button_create(page);
    lv_obj_t *icon;
    lv_obj_t *sym;

    ui_strip(btn);
    ui_clickable(btn);
    lv_obj_set_size(btn, 98, 105);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(btn, 8, 0);
    lv_obj_set_style_transform_pivot_x(btn, 48, 0);
    lv_obj_set_style_transform_pivot_y(btn, 40, 0);
    lv_obj_set_style_transform_scale(btn, 230, LV_STATE_PRESSED);
    lv_obj_add_event_cb(btn, on_tile, LV_EVENT_SHORT_CLICKED, (void *)d);

    icon = lv_obj_create(btn);
    ui_strip(icon);
    lv_obj_set_size(icon, 69, 69);
    lv_obj_set_style_radius(icon, 21, 0);
    lv_obj_set_style_clip_corner(icon, false, 0);
    lv_obj_set_style_bg_color(icon, ui_col(COL_ICON_BG), 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(icon, 1, 0);
    lv_obj_set_style_border_color(icon, ui_col(0x3A3D36), 0);
    lv_obj_set_style_shadow_width(icon, 12, 0);
    lv_obj_set_style_shadow_opa(icon, LV_OPA_20, 0);
    lv_obj_set_style_shadow_ofs_y(icon, 6, 0);
    if (d->lime) {
        lv_obj_set_style_bg_color(icon, lv_color_hex(0x2A3318), 0);
        lv_obj_set_style_border_color(icon, lv_color_hex(0x5A6B28), 0);
    }
    if (d->outline) {
        lv_obj_set_style_bg_opa(icon, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_color(icon, ui_col(0x5B5F55), 0);
        lv_obj_set_style_shadow_width(icon, 0, 0);
    }
    sym = ui_icon(icon, d->ico, 30, d->tint);
    lv_obj_center(sym);

    if (d->badge) {
        s_badge = lv_label_create(icon);
        lv_obj_set_clickable(s_badge, false);
        lv_obj_set_style_text_font(s_badge, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(s_badge, ui_col(COL_LIME_INK), 0);
        lv_obj_set_style_bg_color(s_badge, ui_col(COL_LIME), 0);
        lv_obj_set_style_bg_opa(s_badge, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(s_badge, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_pad_hor(s_badge, 5, 0);
        lv_obj_set_style_pad_ver(s_badge, 1, 0);
        lv_label_set_text(s_badge, "3");
        lv_obj_align(s_badge, LV_ALIGN_TOP_RIGHT, 6, -6);
    }
    if (d->light_dot || d->fan_dot) {
        lv_obj_t *dot = lv_obj_create(icon);
        ui_strip(dot);
        lv_obj_set_size(dot, 9, 9);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(dot, ui_col(0x55584F), 0);
        lv_obj_set_style_border_width(dot, 2, 0);
        lv_obj_set_style_border_color(dot, ui_col(COL_BG), 0);
        lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, 2, 2);
        if (d->light_dot) {
            s_light_dot = dot;
        }
        if (d->fan_dot) {
            s_fan_dot = dot;
        }
    }

    ui_label(btn, d->title, &lv_font_montserrat_14, 0xE9EBE5);
    return btn;
}

static lv_obj_t *make_page(lv_obj_t *carousel, const ui_tile_desc_t *tiles, size_t n)
{
    lv_obj_t *page = lv_obj_create(carousel);
    size_t i;

    ui_strip(page);
    lv_obj_set_size(page, 480, LV_PCT(100));
    lv_obj_set_style_pad_hor(page, 22, 0);
    lv_obj_set_style_pad_ver(page, 7, 0);
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(page, 14, 0);
    lv_obj_set_style_pad_row(page, 23, 0);
    lv_obj_set_overflow_visible(page, true);
    for (i = 0; i < n; i++) {
        make_tile(page, &tiles[i]);
    }
    return page;
}

static void enter_home(lv_obj_t *root)
{
    lv_obj_t *welcome;
    lv_obj_t *chip;
    lv_obj_t *carousel;
    char buf[16];
    deck_snapshot_t snap;

    s_badge = NULL;
    s_light_dot = NULL;
    s_fan_dot = NULL;
    deck_get(&snap);

    welcome = lv_obj_create(root);
    ui_strip(welcome);
    lv_obj_set_width(welcome, lv_pct(100));
    lv_obj_set_height(welcome, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(welcome, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(welcome, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_margin_top(welcome, 8, 0);
    lv_obj_set_style_margin_bottom(welcome, 22, 0);

    {
        lv_obj_t *left = lv_obj_create(welcome);
        ui_strip(left);
        lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
        s_greet = ui_label(left, snap.greeting, &lv_font_montserrat_14, COL_MUTED);
        ui_label(left, "DeskDeck", &lv_font_montserrat_28, COL_INK);
    }

    chip = lv_obj_create(welcome);
    ui_strip(chip);
    ui_style_card(chip);
    lv_obj_set_size(chip, LV_SIZE_CONTENT, 36);
    lv_obj_set_style_radius(chip, 99, 0);
    lv_obj_set_style_pad_hor(chip, 12, 0);
    lv_obj_set_flex_flow(chip, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(chip, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(chip, 7, 0);
    ui_icon(chip, &ui_ico_sun, 17, COL_LIME);
    snprintf(buf, sizeof(buf), "%d°", snap.weather_c);
    s_weather = ui_label(chip, buf, &lv_font_montserrat_14, COL_INK);

    carousel = lv_obj_create(root);
    ui_strip(carousel);
    ui_clickable(carousel);
    lv_obj_set_scrollable(carousel, true);
    lv_obj_set_scroll_one(carousel, true);
    lv_obj_set_overflow_visible(carousel, true);
    lv_obj_set_width(carousel, 480);
    lv_obj_set_flex_grow(carousel, 1);
    lv_obj_set_style_min_height(carousel, 247, 0);
    lv_obj_set_style_translate_x(carousel, -22, 0);
    lv_obj_set_flex_flow(carousel, LV_FLEX_FLOW_ROW);
    lv_obj_set_scroll_dir(carousel, LV_DIR_HOR);
    lv_obj_set_scroll_snap_x(carousel, LV_SCROLL_SNAP_START);
    lv_obj_set_scroll_elastic(carousel, false);
    make_page(carousel, s_page0, sizeof(s_page0) / sizeof(s_page0[0]));
    make_page(carousel, s_page1, sizeof(s_page1) / sizeof(s_page1[0]));

    s_seq = 0;
    poll_home();
}

static void poll_home(void)
{
    deck_snapshot_t snap;
    char buf[16];

    deck_get(&snap);
    if (s_greet == NULL || snap.seq == s_seq) {
        return;
    }
    s_seq = snap.seq;
    lv_label_set_text(s_greet, snap.greeting);
    snprintf(buf, sizeof(buf), "%d°", snap.weather_c);
    lv_label_set_text(s_weather, buf);
    if (s_badge != NULL) {
        snprintf(buf, sizeof(buf), "%u", snap.device_count);
        lv_label_set_text(s_badge, buf);
    }
    if (s_light_dot != NULL) {
        lv_obj_set_style_bg_color(s_light_dot, ui_col(snap.lights ? COL_LIME : 0x55584F), 0);
    }
    if (s_fan_dot != NULL) {
        lv_obj_set_style_bg_color(s_fan_dot, ui_col(snap.fan ? COL_LIME : 0x55584F), 0);
    }
}

static void exit_home(void)
{
    s_greet = NULL;
    s_weather = NULL;
    s_badge = NULL;
    s_light_dot = NULL;
    s_fan_dot = NULL;
}

void scr_home_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_HOME,
        .on_entry = enter_home,
        .on_do = poll_home,
        .on_exit = exit_home,
    };
    ui_scr_reg(&ops);
}
