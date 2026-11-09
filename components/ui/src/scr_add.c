#include "ui_scr.h"

#include "ui_priv.h"
#include "ui_theme.h"

#include <stddef.h>

typedef struct {
    const char *title;
    const char *sub;
    const lv_image_dsc_t *ico;
} add_opt_t;

static const add_opt_t s_opts[] = {
    { "Weather", "Local forecast", &ui_ico_sun },
    { "Calendar", "Today's agenda", &ui_ico_clock },
    { "Quick scene", "One-tap automation", &ui_ico_spark },
};

static void on_pick(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_HOME);
}

static void enter_add(lv_obj_t *root)
{
    lv_obj_t *hero;
    lv_obj_t *badge;
    lv_obj_t *list;
    size_t i;

    ui_title_bar(root, "CUSTOMIZE", "Add feature");

    hero = lv_obj_create(root);
    ui_strip(hero);
    lv_obj_set_width(hero, lv_pct(100));
    lv_obj_set_height(hero, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(hero, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(hero, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_ver(hero, 16, 0);
    lv_obj_set_style_pad_row(hero, 5, 0);

    badge = lv_obj_create(hero);
    ui_strip(badge);
    lv_obj_set_size(badge, 66, 66);
    lv_obj_set_style_radius(badge, 22, 0);
    lv_obj_set_style_bg_color(badge, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
    ui_icon(badge, &ui_ico_plus, 34, COL_LIME_INK);
    lv_obj_center(lv_obj_get_child(badge, 0));

    ui_label(hero, "Grow your panel", &ui_font_sg_22, COL_INK);
    ui_label(hero, "Choose a new shortcut to add to your home screen.", &ui_font_dm_11,
             COL_MUTED);

    list = lv_obj_create(root);
    ui_strip(list);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_flex_grow(list, 1);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 8, 0);

    for (i = 0; i < sizeof(s_opts) / sizeof(s_opts[0]); i++) {
        lv_obj_t *row = lv_button_create(list);
        lv_obj_t *icon;
        lv_obj_t *txt;

        ui_strip(row);
        ui_clickable(row);
        ui_style_card(row);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_height(row, 66);
        lv_obj_set_style_radius(row, 19, 0);
        lv_obj_set_style_pad_hor(row, 15, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_add_event_cb(row, on_pick, LV_EVENT_SHORT_CLICKED, NULL);

        icon = lv_obj_create(row);
        ui_strip(icon);
        lv_obj_set_size(icon, 40, 40);
        lv_obj_set_style_radius(icon, 13, 0);
        lv_obj_set_style_bg_color(icon, lv_color_hex(0x2A3318), 0);
        lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
        lv_obj_set_style_margin_right(icon, 12, 0);
        ui_icon(icon, s_opts[i].ico, 24, COL_LIME);
        lv_obj_center(lv_obj_get_child(icon, 0));

        txt = lv_obj_create(row);
        ui_strip(txt);
        lv_obj_set_flex_grow(txt, 1);
        lv_obj_set_height(txt, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(txt, 4, 0);
        ui_label(txt, s_opts[i].title, &ui_font_sg_16, COL_INK);
        ui_label(txt, s_opts[i].sub, &ui_font_dm_11, COL_MUTED);
        ui_icon(row, &ui_ico_plus, 20, COL_MUTED);
    }
}

static void poll_add(void)
{
}

static void exit_add(void)
{
}

void scr_add_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_ADD,
        .on_entry = enter_add,
        .on_do = poll_add,
        .on_exit = exit_add,
    };
    ui_scr_reg(&ops);
}
