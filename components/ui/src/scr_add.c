#include "ui_scr.h"
#include "scr_camera.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stddef.h>
#include <stdio.h>

typedef struct {
    const char *label;
    const char *desc;
    const lv_image_dsc_t *ico;
    deck_type_t type;
} supported_btn_t;

static const supported_btn_t s_buttons[] = {
    { "Light",   "Toggle your desk light",   &ui_ico_bulb,        DECK_TYPE_LIGHT },
    { "Fan",     "Control room air flow",    &ui_ico_fan,         DECK_TYPE_FAN },
    { "AC",      "Set room temperature",     &ui_ico_thermometer, DECK_TYPE_CLIMATE },
    { "Weather", "View current conditions",  &ui_ico_sun,         DECK_TYPE_WEATHER },
    { "Radio",   "Open your desk radio",     &ui_ico_play,        DECK_TYPE_PLAYER },
    { "Scenes",  "Run room automations",     &ui_ico_spark,       DECK_TYPE_LIGHT },
    { "Camera",  "View a Pi camera stream",  &ui_ico_camera,      DECK_TYPE_CAMERA },
};

#define BUTTONS_COUNT (sizeof(s_buttons) / sizeof(s_buttons[0]))

static uint8_t s_selected_idx;
static lv_obj_t *s_rows[BUTTONS_COUNT];
static lv_obj_t *s_confirm_ico;
static lv_obj_t *s_confirm_label;

static void update_selection_ui(void)
{
    size_t i;

    for (i = 0; i < BUTTONS_COUNT; i++) {
        bool sel = (i == s_selected_idx);
        lv_obj_set_style_bg_color(s_rows[i], ui_col(sel ? 0x2A3318 : COL_CARD), 0);
        lv_obj_set_style_border_color(s_rows[i], ui_col(sel ? COL_LIME : COL_LINE), 0);
    }
    if (s_confirm_ico != NULL) {
        lv_image_set_src(s_confirm_ico, s_buttons[s_selected_idx].ico);
    }
    if (s_confirm_label != NULL) {
        lv_label_set_text(s_confirm_label, s_buttons[s_selected_idx].label);
    }
}

static void on_row_clicked(lv_event_t *e)
{
    uint8_t idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    if (idx < BUTTONS_COUNT) {
        s_selected_idx = idx;
        update_selection_ui();
    }
}

static void format_button_name(char *dst, size_t dst_len, const supported_btn_t *b)
{
    deck_id_t ids[DECK_OBJ_MAX];
    deck_obj_t one;
    uint8_t count = deck_get_pinned_ids(ids, DECK_OBJ_MAX);
    uint8_t type_count = 0;
    uint8_t i;

    for (i = 0; i < count; i++) {
        if (deck_get_obj(ids[i], &one) && one.type == b->type) {
            type_count++;
        }
    }
    if (type_count == 0) {
        snprintf(dst, dst_len, "%s", b->label);
    } else {
        snprintf(dst, dst_len, "%s %u", b->label, type_count + 1);
    }
}

static void on_confirm_ok(lv_event_t *e)
{
    const supported_btn_t *b;
    char name[DECK_NAME_LEN];

    (void)e;
    if (s_selected_idx >= BUTTONS_COUNT) {
        return;
    }
    b = &s_buttons[s_selected_idx];
    if (b->type == DECK_TYPE_CAMERA) {
        scr_camera_begin_add();
        ui_sm_post(EVENT_OPEN_CAMERA_SETUP);
        return;
    }
    format_button_name(name, sizeof(name), b);
    (void)deck_create_ext(b->type, name, "Office", true);
    deck_sync_notify();
    ui_sm_post(EVENT_OPEN_HOME);
}

static lv_obj_t *make_button_row(lv_obj_t *parent, const supported_btn_t *b, uint8_t idx)
{
    lv_obj_t *row = lv_button_create(parent);
    lv_obj_t *badge;
    lv_obj_t *txt;

    ui_strip(row);
    ui_clickable(row);
    ui_style_card(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 56);
    lv_obj_set_style_radius(row, 16, 0);
    lv_obj_set_style_pad_hor(row, 12, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(row, on_row_clicked, LV_EVENT_SHORT_CLICKED, (void *)(uintptr_t)idx);

    badge = lv_obj_create(row);
    ui_strip(badge);
    lv_obj_set_size(badge, 36, 36);
    lv_obj_set_style_radius(badge, 11, 0);
    lv_obj_set_style_bg_color(badge, lv_color_hex(0x2A3318), 0);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_right(badge, 10, 0);
    ui_icon(badge, b->ico, 20, COL_LIME);
    lv_obj_center(lv_obj_get_child(badge, 0));

    txt = lv_obj_create(row);
    ui_strip(txt);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(txt, 2, 0);
    ui_label(txt, b->label, &ui_font_sg_16, COL_INK);
    ui_label(txt, b->desc, &ui_font_dm_11, COL_MUTED);

    return row;
}

static void make_confirm_card(lv_obj_t *root)
{
    lv_obj_t *card = lv_obj_create(root);
    lv_obj_t *badge;
    lv_obj_t *mid;
    lv_obj_t *ok_btn;
    lv_obj_t *ok_txt;

    ui_strip(card);
    ui_style_card(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 64);
    lv_obj_set_style_radius(card, 18, 0);
    lv_obj_set_style_pad_hor(card, 12, 0);
    lv_obj_set_style_margin_top(card, 6, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    badge = lv_obj_create(card);
    ui_strip(badge);
    lv_obj_set_size(badge, 40, 40);
    lv_obj_set_style_radius(badge, 12, 0);
    lv_obj_set_style_bg_color(badge, lv_color_hex(0x2A3318), 0);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
    lv_obj_set_style_margin_right(badge, 10, 0);
    s_confirm_ico = ui_icon(badge, s_buttons[s_selected_idx].ico, 22, COL_LIME);
    lv_obj_center(s_confirm_ico);

    mid = lv_obj_create(card);
    ui_strip(mid);
    lv_obj_set_flex_grow(mid, 1);
    lv_obj_set_height(mid, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(mid, 2, 0);
    ui_label(mid, "SELECTED DEVICE", &ui_font_dm_11, COL_MUTED);
    s_confirm_label = ui_label(mid, s_buttons[s_selected_idx].label, &ui_font_sg_16, COL_INK);

    ok_btn = lv_button_create(card);
    ui_strip(ok_btn);
    ui_clickable(ok_btn);
    lv_obj_set_size(ok_btn, 72, 40);
    lv_obj_set_style_radius(ok_btn, 13, 0);
    lv_obj_set_style_bg_color(ok_btn, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(ok_btn, LV_OPA_COVER, 0);
    lv_obj_set_flex_flow(ok_btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ok_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(ok_btn, 4, 0);
    ui_icon(ok_btn, &ui_ico_check, 16, COL_LIME_INK);
    ok_txt = ui_label(ok_btn, "OK", &ui_font_sg_16, COL_LIME_INK);
    lv_obj_set_style_translate_y(ok_txt, 1, 0);
    lv_obj_add_event_cb(ok_btn, on_confirm_ok, LV_EVENT_SHORT_CLICKED, NULL);
}

static void enter_add(lv_obj_t *root)
{
    lv_obj_t *list;
    size_t i;

    ui_title_bar(root, "Button library", "Add button");

    list = lv_obj_create(root);
    ui_strip(list);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_flex_grow(list, 1);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 6, 0);
    lv_obj_set_scrollable(list, true);

    s_selected_idx = 0;
    for (i = 0; i < BUTTONS_COUNT; i++) {
        s_rows[i] = make_button_row(list, &s_buttons[i], (uint8_t)i);
    }

    make_confirm_card(root);
    update_selection_ui();
}

static void poll_add(void)
{
}

static void exit_add(void)
{
    s_confirm_ico = NULL;
    s_confirm_label = NULL;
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
