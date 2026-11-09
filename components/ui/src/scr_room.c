#include "ui_scr.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stdio.h>

static lv_obj_t *s_temp;
static lv_obj_t *s_target;
static lv_obj_t *s_light_icon;
static lv_obj_t *s_light_sub;
static lv_obj_t *s_light_dot;
static lv_obj_t *s_fan_icon;
static lv_obj_t *s_fan_sub;
static lv_obj_t *s_fan_dot;
static uint32_t s_seq;
static deck_id_t s_id_light;
static deck_id_t s_id_fan;
static deck_id_t s_id_climate;

static void poll_room(void);

static void on_light(lv_event_t *e)
{
    (void)e;
    (void)deck_action(s_id_light, DECK_ACT_TOGGLE_ON, NULL);
    poll_room();
}

static void on_fan(lv_event_t *e)
{
    (void)e;
    (void)deck_action(s_id_fan, DECK_ACT_TOGGLE_ON, NULL);
    poll_room();
}

static void on_temp(lv_event_t *e)
{
    int delta = (int)(intptr_t)lv_event_get_user_data(e);
    deck_act_arg_t arg = { .i = delta };
    (void)deck_action(s_id_climate, DECK_ACT_NUDGE_TARGET, &arg);
    poll_room();
}

static lv_obj_t *device_card(lv_obj_t *grid, const lv_image_dsc_t *src, const char *title,
                            lv_event_cb_t cb, bool is_light)
{
    lv_obj_t *btn = lv_button_create(grid);
    lv_obj_t *top;
    lv_obj_t *icon;
    lv_obj_t *dot;
    lv_obj_t *sub;

    ui_strip(btn);
    ui_clickable(btn);
    ui_style_card(btn);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_height(btn, 132);
    lv_obj_set_style_radius(btn, 23, 0);
    lv_obj_set_style_pad_all(btn, 15, 0);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_SHORT_CLICKED, NULL);

    top = lv_obj_create(btn);
    ui_strip(top);
    lv_obj_set_width(top, lv_pct(100));
    lv_obj_set_height(top, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(top, 1);
    lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(top, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    icon = lv_obj_create(top);
    ui_strip(icon);
    lv_obj_set_size(icon, 42, 42);
    lv_obj_set_style_radius(icon, 14, 0);
    lv_obj_set_style_bg_color(icon, ui_col(0x33362F), 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    ui_icon(icon, src, 27, COL_MUTED);
    lv_obj_center(lv_obj_get_child(icon, 0));

    dot = lv_obj_create(top);
    ui_strip(dot);
    lv_obj_set_size(dot, 8, 8);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(dot, ui_col(0x55584F), 0);

    lv_obj_t *txt = lv_obj_create(btn);
    ui_strip(txt);
    lv_obj_set_width(txt, lv_pct(100));
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 4, 0);
    ui_label(txt, title, &ui_font_sg_16, COL_INK);
    sub = ui_label(txt, "Off", &ui_font_dm_14, COL_MUTED);
    if (is_light) {
        s_light_icon = icon;
        s_light_dot = dot;
        s_light_sub = sub;
    } else {
        s_fan_icon = icon;
        s_fan_dot = dot;
        s_fan_sub = sub;
    }
    return btn;
}

static void enter_room(lv_obj_t *root)
{
    lv_obj_t *climate;
    lv_obj_t *left;
    lv_obj_t *copy;
    lv_obj_t *ic;
    lv_obj_t *grid;
    lv_obj_t *row;
    lv_obj_t *mid;

    s_id_light = deck_create(DECK_TYPE_LIGHT, "Desk light");
    s_id_fan = deck_create(DECK_TYPE_FAN, "Air flow");
    s_id_climate = deck_create(DECK_TYPE_CLIMATE, "Climate");
    ui_title_bar(root, "ROOM CONTROLS", "My room");

    climate = lv_obj_create(root);
    ui_strip(climate);
    ui_style_card(climate);
    lv_obj_set_width(climate, lv_pct(100));
    lv_obj_set_height(climate, 115);
    lv_obj_set_style_radius(climate, 25, 0);
    lv_obj_set_style_margin_top(climate, 13, 0);
    lv_obj_set_style_pad_hor(climate, 22, 0);
    lv_obj_set_flex_flow(climate, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(climate, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    left = lv_obj_create(climate);
    ui_strip(left);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(left, 12, 0);

    copy = lv_obj_create(left);
    ui_strip(copy);
    lv_obj_set_size(copy, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(copy, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(copy, 3, 0);
    ui_label(copy, "Current climate", &ui_font_dm_11, COL_MUTED);
    ui_label(copy, "Comfortable", &ui_font_dm_11, COL_MUTED);

    s_temp = ui_label(left, "23°", &ui_font_sg_48, COL_LIME);

    ic = lv_obj_create(climate);
    ui_strip(ic);
    lv_obj_set_size(ic, 57, 57);
    lv_obj_set_style_radius(ic, 18, 0);
    lv_obj_set_style_bg_color(ic, lv_color_hex(0x2A3318), 0);
    lv_obj_set_style_bg_opa(ic, LV_OPA_COVER, 0);
    ui_icon(ic, &ui_ico_thermometer, 35, COL_LIME);
    lv_obj_center(lv_obj_get_child(ic, 0));

    grid = lv_obj_create(root);
    ui_strip(grid);
    lv_obj_set_width(grid, lv_pct(100));
    lv_obj_set_height(grid, LV_SIZE_CONTENT);
    lv_obj_set_style_margin_top(grid, 10, 0);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(grid, 10, 0);
    device_card(grid, &ui_ico_bulb, "Desk light", on_light, true);
    device_card(grid, &ui_ico_fan, "Air flow", on_fan, false);

    row = lv_obj_create(root);
    ui_strip(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 64);
    lv_obj_set_style_margin_top(row, 10, 0);
    lv_obj_set_style_bg_color(row, ui_col(0x242621), 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row, 20, 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_border_color(row, ui_col(COL_LINE), 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(row, 10, 0);

    (void)ui_icon_btn(row, &ui_ico_minus, on_temp, (void *)(intptr_t)-1);
    mid = lv_obj_create(row);
    ui_strip(mid);
    lv_obj_set_size(mid, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(mid, 3, 0);
    ui_label(mid, "TARGET TEMPERATURE", &ui_font_dm_11, COL_MUTED);
    s_target = ui_label(mid, "23°C", &ui_font_sg_16, COL_INK);
    (void)ui_icon_btn(row, &ui_ico_plus, on_temp, (void *)(intptr_t)1);

    s_seq = 0;
    poll_room();
}

static void paint_device(lv_obj_t *icon, lv_obj_t *dot, bool on)
{
    lv_obj_set_style_bg_color(dot, ui_col(on ? COL_LIME : 0x55584F), 0);
    lv_obj_set_style_bg_color(icon, on ? lv_color_hex(0x2A3318) : ui_col(0x33362F), 0);
    lv_obj_set_style_image_recolor(lv_obj_get_child(icon, 0), ui_col(on ? COL_LIME : COL_MUTED), 0);
    if (on) {
        lv_obj_set_style_shadow_width(dot, 8, 0);
        lv_obj_set_style_shadow_color(dot, ui_col(COL_LIME), 0);
        lv_obj_set_style_shadow_opa(dot, LV_OPA_40, 0);
    } else {
        lv_obj_set_style_shadow_width(dot, 0, 0);
    }
}

static void poll_room(void)
{
    uint32_t seq;
    char buf[24];
    deck_obj_t light;
    deck_obj_t fan;
    deck_obj_t cl;
    bool has_cl;

    if (s_temp == NULL) {
        return;
    }
    seq = deck_seq();
    if (seq == s_seq) {
        return;
    }
    s_seq = seq;
    has_cl = deck_get_obj(s_id_climate, &cl);
    snprintf(buf, sizeof(buf), "%d°", has_cl ? cl.attr.climate.temp_c : 0);
    lv_label_set_text(s_temp, buf);
    snprintf(buf, sizeof(buf), "%d°C", has_cl ? cl.attr.climate.target_c : 0);
    lv_label_set_text(s_target, buf);
    if (deck_get_obj(s_id_light, &light)) {
        paint_device(s_light_icon, s_light_dot, light.attr.light.on);
        if (light.attr.light.on) {
            snprintf(buf, sizeof(buf), "%u%% brightness", light.attr.light.brightness_pct);
            lv_label_set_text(s_light_sub, buf);
        } else {
            lv_label_set_text(s_light_sub, "Off");
        }
    }
    if (deck_get_obj(s_id_fan, &fan)) {
        paint_device(s_fan_icon, s_fan_dot, fan.attr.fan.on);
        if (fan.attr.fan.on) {
            snprintf(buf, sizeof(buf), "Speed %u", fan.attr.fan.speed);
            lv_label_set_text(s_fan_sub, buf);
        } else {
            lv_label_set_text(s_fan_sub, "Off");
        }
    }
}

static void exit_room(void)
{
    s_temp = NULL;
    s_target = NULL;
    s_light_icon = NULL;
    s_light_sub = NULL;
    s_light_dot = NULL;
    s_fan_icon = NULL;
    s_fan_sub = NULL;
    s_fan_dot = NULL;
}

void scr_room_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_ROOM,
        .on_entry = enter_room,
        .on_do = poll_room,
        .on_exit = exit_room,
    };
    ui_scr_reg(&ops);
}
