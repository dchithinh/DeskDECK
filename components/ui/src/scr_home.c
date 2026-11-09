#include "ui_scr.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stddef.h>
#include <stdio.h>

typedef struct {
    const char *title;
    const lv_image_dsc_t *ico;
    sm_event_t event;
    deck_type_t type;
    deck_act_t act;
    bool light_dot;
    bool fan_dot;
    bool outline;
    bool lime;
} ui_tile_desc_t;

static const ui_tile_desc_t s_page0[] = {
    { "Focus", &ui_ico_focus, EVENT_OPEN_FOCUS, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, true },
    { "My room", &ui_ico_home, EVENT_OPEN_ROOM, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
    { "Sounds", &ui_ico_music, EVENT_OPEN_MUSIC, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
    { "Settings", &ui_ico_settings, EVENT_OPEN_SETTINGS, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
    { "Timer", &ui_ico_clock, EVENT_OPEN_FOCUS, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
    { "Evening", &ui_ico_moon, EVENT_NONE, DECK_TYPE_SETTINGS, DECK_ACT_EVENING, false, false, false, false },
};

static const ui_tile_desc_t s_page1[] = {
    { "Weather", &ui_ico_sun, EVENT_OPEN_ROOM, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
    { "Desk light", &ui_ico_bulb, EVENT_NONE, DECK_TYPE_LIGHT, DECK_ACT_TOGGLE_ON, true, false, false, false },
    { "Air flow", &ui_ico_fan, EVENT_NONE, DECK_TYPE_FAN, DECK_ACT_TOGGLE_ON, false, true, false, false },
    { "Climate", &ui_ico_thermometer, EVENT_OPEN_ROOM, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
    { "Radio", &ui_ico_play, EVENT_OPEN_MUSIC, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
    { "Scenes", &ui_ico_spark, EVENT_OPEN_ADD, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
};

static const ui_tile_desc_t s_page2[] = {
    { "Display", &ui_ico_sun, EVENT_OPEN_SETTINGS, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
    { "Tasks", &ui_ico_check, EVENT_OPEN_FOCUS, DECK_TYPE_NONE, DECK_ACT_NONE, false, false, false, false },
};

static lv_obj_t *s_greet;
static lv_obj_t *s_weather;
static lv_obj_t *s_light_dot;
static lv_obj_t *s_fan_dot;
static uint32_t s_seq;
static deck_id_t s_id_settings;
static deck_id_t s_id_weather;
static deck_id_t s_id_light;
static deck_id_t s_id_fan;

static void poll_home(void);

static void on_tile(lv_event_t *e)
{
    const ui_tile_desc_t *d = lv_event_get_user_data(e);

    if (d == NULL) {
        return;
    }
    if (d->act != DECK_ACT_NONE && d->type != DECK_TYPE_NONE) {
        const char *nm = d->title;
        deck_id_t id;

        if (d->type == DECK_TYPE_SETTINGS) {
            id = deck_create(DECK_TYPE_SETTINGS, "Settings");
        } else {
            id = deck_create(d->type, nm);
        }
        (void)deck_action(id, d->act, NULL);
        poll_home();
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
    lv_obj_set_width(btn, lv_pct(33));
    lv_obj_set_height(btn, 148);
    lv_obj_set_style_min_width(btn, 0, 0);
    lv_obj_set_overflow_visible(btn, true);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(btn, 10, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(btn, 0, LV_STATE_PRESSED);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_TRANSP, LV_STATE_PRESSED);
    lv_obj_set_style_transform_pivot_x(btn, 54, 0);
    lv_obj_set_style_transform_pivot_y(btn, 64, 0);
    lv_obj_set_style_transform_scale(btn, 230, LV_STATE_PRESSED);
    lv_obj_add_event_cb(btn, on_tile, LV_EVENT_SHORT_CLICKED, (void *)d);

    icon = lv_obj_create(btn);
    ui_strip(icon);
    lv_obj_set_size(icon, 108, 108);
    lv_obj_set_style_radius(icon, 30, 0);
    lv_obj_set_style_bg_color(icon, ui_col(COL_ICON_BG), 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(icon, 1, 0);
    lv_obj_set_style_border_color(icon, ui_col(0x3A3D36), 0);
    lv_obj_set_style_shadow_width(icon, 0, 0);
    lv_obj_set_style_shadow_opa(icon, LV_OPA_TRANSP, 0);
    if (d->lime) {
        lv_obj_set_style_bg_color(icon, lv_color_hex(0x2B2F21), 0);
        lv_obj_set_style_border_color(icon, lv_color_hex(0x5F6C39), 0);
    }
    if (d->outline) {
        lv_obj_set_style_bg_opa(icon, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(icon, 2, 0);
        lv_obj_set_style_border_color(icon, ui_col(0x5B5F55), 0);
    }
    {
        uint32_t ink = COL_INK;
        if (d->lime) {
            ink = COL_LIME;
        } else if (d->outline) {
            ink = 0xA5AA9F;
        }
        sym = ui_icon(icon, d->ico, 50, ink);
        lv_obj_center(sym);
    }

    if (d->light_dot || d->fan_dot) {
        lv_obj_t *dot = lv_obj_create(btn);
        ui_strip(dot);
        lv_obj_set_size(dot, 9, 9);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(dot, ui_col(0x55584F), 0);
        lv_obj_set_style_border_width(dot, 2, 0);
        lv_obj_set_style_border_color(dot, ui_col(COL_BG), 0);
        lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -12, 3);
        if (d->light_dot) {
            s_light_dot = dot;
        }
        if (d->fan_dot) {
            s_fan_dot = dot;
        }
    }

    ui_label(btn, d->title, &ui_font_dm_18, 0xE9EBE5);
    return btn;
}

static lv_obj_t *make_page(lv_obj_t *carousel, const ui_tile_desc_t *tiles, size_t n)
{
    lv_obj_t *page = lv_obj_create(carousel);
    size_t i;

    ui_strip(page);
    lv_obj_set_width(page, lv_pct(100));
    lv_obj_set_height(page, lv_pct(100));
    lv_obj_set_style_pad_ver(page, 4, 0);
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(page, 0, 0);
    lv_obj_set_style_pad_row(page, 8, 0);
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
    deck_obj_t set;
    deck_obj_t wx;
    bool has_set;
    bool has_wx;

    s_light_dot = NULL;
    s_fan_dot = NULL;
    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    s_id_weather = deck_create(DECK_TYPE_WEATHER, "Weather");
    s_id_light = deck_create(DECK_TYPE_LIGHT, "Desk light");
    s_id_fan = deck_create(DECK_TYPE_FAN, "Air flow");
    has_set = deck_get_obj(s_id_settings, &set);
    has_wx = deck_get_obj(s_id_weather, &wx);

    welcome = lv_obj_create(root);
    ui_strip(welcome);
    lv_obj_set_width(welcome, lv_pct(100));
    lv_obj_set_height(welcome, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(welcome, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(welcome, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_margin_top(welcome, 8, 0);
    lv_obj_set_style_margin_bottom(welcome, 12, 0);

    {
        lv_obj_t *left = lv_obj_create(welcome);
        ui_strip(left);
        lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(left, 4, 0);
        {
            s_greet = ui_label(left, has_set ? set.attr.settings.time.greeting : "",
                    &ui_font_dm_16, COL_MUTED);
        }
        lv_obj_set_style_text_letter_space(s_greet, 2, 0);
        {
            lv_obj_t *title = ui_label(left, "DeskDeck", &ui_font_sg_27, COL_INK);
            lv_obj_set_style_translate_y(title, 4, 0);
        }
    }

    chip = lv_obj_create(welcome);
    ui_strip(chip);
    ui_style_card(chip);
    lv_obj_set_height(chip, LV_SIZE_CONTENT);
    lv_obj_set_width(chip, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(chip, 99, 0);
    lv_obj_set_style_pad_hor(chip, 12, 0);
    lv_obj_set_style_pad_ver(chip, 8, 0);
    lv_obj_set_flex_flow(chip, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(chip, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(chip, 7, 0);
    ui_icon(chip, &ui_ico_sun, 20, COL_LIME);
    snprintf(buf, sizeof(buf), "%d°", has_wx ? wx.attr.weather.temp_c : 0);
    s_weather = ui_label(chip, buf, &ui_font_sg_16, COL_INK);

    carousel = lv_obj_create(root);
    ui_strip(carousel);
    ui_clickable(carousel);
    lv_obj_set_scrollable(carousel, true);
    lv_obj_set_scroll_one(carousel, true);
    lv_obj_set_overflow_visible(carousel, true);
    lv_obj_set_width(carousel, lv_pct(100));
    lv_obj_set_flex_grow(carousel, 1);
    lv_obj_set_style_min_height(carousel, 304, 0);
    lv_obj_set_flex_flow(carousel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(carousel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scroll_dir(carousel, LV_DIR_HOR);
    lv_obj_set_scroll_snap_x(carousel, LV_SCROLL_SNAP_START);
    lv_obj_set_scroll_elastic(carousel, false);
    make_page(carousel, s_page0, sizeof(s_page0) / sizeof(s_page0[0]));
    make_page(carousel, s_page1, sizeof(s_page1) / sizeof(s_page1[0]));
    make_page(carousel, s_page2, sizeof(s_page2) / sizeof(s_page2[0]));

    s_seq = 0;
    poll_home();
}

static void poll_home(void)
{
    uint32_t seq;
    char buf[16];
    deck_obj_t set;
    deck_obj_t wx;
    deck_obj_t light;
    deck_obj_t fan;

    if (s_greet == NULL) {
        return;
    }
    seq = deck_seq();
    if (seq == s_seq) {
        return;
    }
    s_seq = seq;
    if (deck_get_obj(s_id_settings, &set)) {
        char greet[DECK_GREET_LEN];
        size_t i;
        const char *src = set.attr.settings.time.greeting;

        for (i = 0; src[i] != '\0' && i + 1 < sizeof(greet); i++) {
            char c = src[i];
            if (c >= 'a' && c <= 'z') {
                c = (char)(c - 'a' + 'A');
            }
            greet[i] = c;
        }
        greet[i] = '\0';
        lv_label_set_text(s_greet, greet);
    }
    if (deck_get_obj(s_id_weather, &wx)) {
        snprintf(buf, sizeof(buf), "%d°", wx.attr.weather.temp_c);
        lv_label_set_text(s_weather, buf);
    }
    if (s_light_dot != NULL && deck_get_obj(s_id_light, &light)) {
        lv_obj_set_style_bg_color(s_light_dot, ui_col(light.attr.light.on ? COL_LIME : 0x55584F), 0);
    }
    if (s_fan_dot != NULL && deck_get_obj(s_id_fan, &fan)) {
        lv_obj_set_style_bg_color(s_fan_dot, ui_col(fan.attr.fan.on ? COL_LIME : 0x55584F), 0);
    }
}

static void exit_home(void)
{
    s_greet = NULL;
    s_weather = NULL;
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
