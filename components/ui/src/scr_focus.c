#include "ui_scr.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stdio.h>

static lv_obj_t *s_arc;
static lv_obj_t *s_status;
static lv_obj_t *s_min;
static lv_obj_t *s_sec;
static lv_obj_t *s_start_ico;
static lv_obj_t *s_start_lab;
static lv_obj_t *s_p15;
static lv_obj_t *s_p25;
static lv_obj_t *s_p45;
static uint32_t s_seq;
static deck_id_t s_id_focus;

static void poll_focus(void);

static void paint_preset(lv_obj_t *btn, bool on)
{
    lv_obj_set_style_bg_color(btn, ui_col(on ? COL_LIME : COL_BG), 0);
    lv_obj_set_style_bg_opa(btn, on ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(btn, 0), ui_col(on ? COL_LIME_INK : COL_MUTED), 0);
}

static void on_preset(lv_event_t *e)
{
    uint8_t min = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    deck_act_arg_t arg = { .u8 = min };
    (void)deck_action(s_id_focus, DECK_ACT_SET_MINUTES, &arg);
    poll_focus();
}

static void on_reset(lv_event_t *e)
{
    (void)e;
    (void)deck_action(s_id_focus, DECK_ACT_RESET, NULL);
    poll_focus();
}

static void on_toggle(lv_event_t *e)
{
    (void)e;
    (void)deck_action(s_id_focus, DECK_ACT_TOGGLE_RUN, NULL);
    poll_focus();
}

static void on_skip(lv_event_t *e)
{
    (void)e;
    deck_act_arg_t arg = { .u16 = 60 };
    (void)deck_action(s_id_focus, DECK_ACT_SKIP_S, &arg);
    poll_focus();
}

static lv_obj_t *preset_btn(lv_obj_t *row, const char *txt, uint8_t min)
{
    lv_obj_t *btn = lv_button_create(row);
    lv_obj_t *lab;

    ui_strip(btn);
    ui_clickable(btn);
    lv_obj_set_size(btn, 58, 30);
    lv_obj_set_style_radius(btn, 99, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, ui_col(COL_LINE), 0);
    lab = ui_label(btn, txt, &ui_font_dm_11, COL_MUTED);
    lv_obj_center(lab);
    lv_obj_add_event_cb(btn, on_preset, LV_EVENT_SHORT_CLICKED, (void *)(uintptr_t)min);
    return btn;
}

static void enter_focus(lv_obj_t *root)
{
    lv_obj_t *wrap;
    lv_obj_t *face;
    lv_obj_t *presets;
    lv_obj_t *actions;
    lv_obj_t *start;

    s_id_focus = deck_create(DECK_TYPE_FOCUS, "Focus");
    ui_title_bar(root, "POMODORO TIMER", "Focus");

    wrap = lv_obj_create(root);
    ui_strip(wrap);
    lv_obj_set_width(wrap, lv_pct(100));
    lv_obj_set_height(wrap, 244);
    lv_obj_set_flex_flow(wrap, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(wrap, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    s_arc = lv_arc_create(wrap);
    lv_obj_set_size(s_arc, 220, 220);
    lv_arc_set_rotation(s_arc, 270);
    lv_arc_set_bg_angles(s_arc, 0, 360);
    lv_arc_set_range(s_arc, 0, 360);
    lv_obj_remove_style(s_arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(s_arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(s_arc, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_arc, ui_col(0x343730), LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_arc, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_arc, ui_col(COL_LIME), LV_PART_INDICATOR);

    face = lv_obj_create(s_arc);
    ui_strip(face);
    lv_obj_set_size(face, 168, 168);
    lv_obj_center(face);
    lv_obj_set_flex_flow(face, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(face, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    s_status = ui_label(face, "Ready when you are", &ui_font_dm_11, COL_MUTED);
    {
        lv_obj_t *clock = lv_obj_create(face);
        ui_strip(clock);
        lv_obj_set_size(clock, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(clock, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(clock, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(clock, 2, 0);
        s_min = ui_label(clock, "25", &ui_font_sg_48, COL_INK);
        ui_label(clock, ":", &ui_font_sg_48, COL_LIME);
        s_sec = ui_label(clock, "00", &ui_font_sg_48, COL_INK);
    }
    {
        lv_obj_t *ses = ui_label(face, "SESSION 01 OF 04", &ui_font_dm_11, 0x686C62);
        lv_obj_set_style_text_letter_space(ses, 1, 0);
    }

    presets = lv_obj_create(root);
    ui_strip(presets);
    lv_obj_set_width(presets, lv_pct(100));
    lv_obj_set_height(presets, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(presets, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(presets, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(presets, 8, 0);
    s_p15 = preset_btn(presets, "15m", 15);
    s_p25 = preset_btn(presets, "25m", 25);
    s_p45 = preset_btn(presets, "45m", 45);

    actions = lv_obj_create(root);
    ui_strip(actions);
    lv_obj_set_width(actions, lv_pct(100));
    lv_obj_set_height(actions, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(actions, 12, 0);
    lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(actions, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(actions, 15, 0);

    {
        lv_obj_t *reset = ui_icon_btn(actions, &ui_ico_clock, on_reset, NULL);
        lv_obj_set_size(reset, 45, 45);
        lv_obj_set_style_radius(reset, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_image_recolor(lv_obj_get_child(reset, 0), ui_col(COL_MUTED), 0);
    }

    start = lv_button_create(actions);
    ui_strip(start);
    ui_clickable(start);
    lv_obj_set_size(start, 140, 54);
    lv_obj_set_style_radius(start, 99, 0);
    lv_obj_set_style_bg_color(start, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(start, LV_OPA_COVER, 0);
    lv_obj_set_flex_flow(start, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(start, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(start, 8, 0);
    s_start_ico = ui_icon(start, &ui_ico_play, 28, COL_LIME_INK);
    s_start_lab = ui_label(start, "Start", &ui_font_dm_14, COL_LIME_INK);
    lv_obj_add_event_cb(start, on_toggle, LV_EVENT_SHORT_CLICKED, NULL);

    {
        lv_obj_t *skip = ui_icon_btn(actions, &ui_ico_chevron, on_skip, NULL);
        lv_obj_set_size(skip, 45, 45);
        lv_obj_set_style_radius(skip, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_image_recolor(lv_obj_get_child(skip, 0), ui_col(COL_MUTED), 0);
    }

    s_seq = 0;
    poll_focus();
}

static void poll_focus(void)
{
    deck_snapshot_t snap;
    char buf[16];
    int32_t ang;
    const char *st;
    const char *go;
    const lv_image_dsc_t *ico;

    const deck_obj_t *fo;
    const deck_focus_attr_t *f;

    deck_get(&snap);
    fo = deck_snap_type(&snap, DECK_TYPE_FOCUS);
    if (s_min == NULL || fo == NULL || snap.seq == s_seq) {
        return;
    }
    s_seq = snap.seq;
    f = &fo->attr.focus;
    snprintf(buf, sizeof(buf), "%02u", f->remain_s / 60);
    lv_label_set_text(s_min, buf);
    snprintf(buf, sizeof(buf), "%02u", f->remain_s % 60);
    lv_label_set_text(s_sec, buf);
    if (f->len_s == 0) {
        ang = 0;
    } else {
        ang = (int32_t)((360u * f->remain_s) / f->len_s);
    }
    lv_arc_set_value(s_arc, ang);
    if (f->run) {
        st = "Stay focused";
        go = "Pause";
        ico = &ui_ico_pause;
    } else if (f->remain_s == 0) {
        st = "Nice work";
        go = "Again";
        ico = &ui_ico_play;
    } else {
        st = "Ready when you are";
        go = "Start";
        ico = &ui_ico_play;
    }
    lv_label_set_text(s_status, st);
    lv_label_set_text(s_start_lab, go);
    lv_image_set_src(s_start_ico, ico);
    paint_preset(s_p15, f->len_s == 15 * 60);
    paint_preset(s_p25, f->len_s == 25 * 60);
    paint_preset(s_p45, f->len_s == 45 * 60);
}

static void exit_focus(void)
{
    (void)deck_action(s_id_focus, DECK_ACT_PAUSE, NULL);
    s_arc = NULL;
    s_status = NULL;
    s_min = NULL;
    s_sec = NULL;
    s_start_ico = NULL;
    s_start_lab = NULL;
    s_p15 = NULL;
    s_p25 = NULL;
    s_p45 = NULL;
}

void scr_focus_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_FOCUS,
        .on_entry = enter_focus,
        .on_do = poll_focus,
        .on_exit = exit_focus,
    };
    ui_scr_reg(&ops);
}
