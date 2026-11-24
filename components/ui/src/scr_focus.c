#include "ui_scr.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define TAB_TIMER 0
#define TAB_TODAY 1
#define TAB_WEEK  2

/* Focus session state */
static uint8_t s_cur_tab = TAB_TIMER;
static uint16_t s_session_length = 25;
static uint16_t s_daily_goal = 150;
static bool s_auto_break = true;
static uint16_t s_completed_sessions;
static uint16_t s_tracked_minutes;
static bool s_full_mode = false;
static uint32_t s_last_touch_ticks = 0;
static uint32_t s_seq = 0;
static deck_focus_history_t s_painted_history;
static uint16_t s_painted_goal;
static uint32_t s_painted_date;
static bool s_stats_valid;
#ifdef UI_SIM
static time_t s_test_now;
void scr_focus_test_set_now(time_t now) { s_test_now = now; }
#endif
static deck_id_t s_id_focus = 0;

/* Main Focus widgets */
static lv_obj_t *s_tab_btns[3];
static lv_obj_t *s_tab_lines[3];
static lv_obj_t *s_tab_views[3];

/* Timer widgets */
static lv_obj_t *s_arc;
static lv_obj_t *s_status;
static lv_obj_t *s_min;
static lv_obj_t *s_sec;
static lv_obj_t *s_session_sub;
static lv_obj_t *s_start_ico;
static lv_obj_t *s_start_lab;

/* Ambient Full Mode widgets */
static lv_obj_t *s_full_overlay;
static lv_obj_t *s_full_min;
static lv_obj_t *s_full_sec;
static lv_obj_t *s_full_meta;
static lv_obj_t *s_full_bar;

static int32_t two_digit_width(const lv_font_t *font)
{
    uint16_t max_w = 0;
    char d;

    for (d = '0'; d <= '9'; d++) {
        uint16_t w = lv_font_get_glyph_width(font, (uint32_t)d, 0);

        if (w > max_w) {
            max_w = w;
        }
    }
    return (int32_t)max_w * 2;
}

static void pin_two_digit_label(lv_obj_t *lab, const lv_font_t *font)
{
    int32_t w = two_digit_width(font);

    lv_obj_set_width(lab, w);
    lv_obj_set_style_min_width(lab, w, 0);
    lv_obj_set_style_max_width(lab, w, 0);
    lv_obj_set_style_text_align(lab, LV_TEXT_ALIGN_CENTER, 0);
}

/* Today widgets */
static lv_obj_t *s_today_time;
static lv_obj_t *s_today_sub;
static lv_obj_t *s_today_goal_pct;
static lv_obj_t *s_today_goal_arc;
static lv_obj_t *s_today_streak;
static lv_obj_t *s_today_best;
static lv_obj_t *s_today_best_sub;
static lv_obj_t *s_recent_rows[3];
static lv_obj_t *s_recent_times[3];
static lv_obj_t *s_recent_durations[3];
static lv_obj_t *s_recent_goal;

/* Week widgets */
static lv_obj_t *s_week_time;
static lv_obj_t *s_week_goal_lab;
static lv_obj_t *s_week_goal_bar;
static lv_obj_t *s_week_bars[7];
static lv_obj_t *s_week_avg;
static lv_obj_t *s_week_best;

/* Settings widgets */
static lv_obj_t *s_routine_val;
static lv_obj_t *s_dur_btns[3];
static lv_obj_t *s_goal_val;
static lv_obj_t *s_goal_sub;
static lv_obj_t *s_break_sw;
static lv_obj_t *s_break_knob;

static void poll_focus(void);
static void switch_tab(uint8_t tab);
static void reset_idle(void);

static void enable_vertical_scroll(lv_obj_t *obj)
{
    lv_obj_set_clickable(obj, true);
    lv_obj_set_scrollable(obj, true);
    lv_obj_set_scroll_dir(obj, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
}

static void on_back_home(lv_event_t *e)
{
    (void)e;
    s_full_mode = false;
    ui_sm_post(EVENT_OPEN_HOME);
}

static void on_open_settings(lv_event_t *e)
{
    (void)e;
    s_full_mode = false;
    ui_sm_post(EVENT_OPEN_FOCUS_SETTINGS);
}

static void on_back_focus(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_FOCUS);
}

static void on_touch_focus(lv_event_t *e)
{
    (void)e;
    reset_idle();
}

static void reset_idle(void)
{
    s_last_touch_ticks = lv_tick_get();
    if (s_full_mode && s_full_overlay != NULL) {
        s_full_mode = false;
        lv_obj_set_hidden(s_full_overlay, true);
    }
}

static void on_toggle_run(lv_event_t *e)
{
    deck_obj_t fo;

    (void)e;
    reset_idle();
    if (deck_get_obj(s_id_focus, &fo)) {
        if (fo.attr.focus.timer.remain_s == 0) {
            deck_act_arg_t arg = { .u8 = (uint8_t)s_session_length };
            (void)deck_action(s_id_focus, DECK_ACT_FOCUS_SET_DURATION, &arg);
        }
    }
    (void)deck_action(s_id_focus, DECK_ACT_TOGGLE_RUN, NULL);
    poll_focus();
}

/* --------------------------------------------------------------------------
 * Navigation Tab Bar
 * -------------------------------------------------------------------------- */

static void on_tab_click(lv_event_t *e)
{
    uint8_t tab = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    reset_idle();
    switch_tab(tab);
}

static void style_tab_btn(uint8_t i, bool active)
{
    lv_obj_t *btn = s_tab_btns[i];
    lv_obj_t *line = s_tab_lines[i];
    lv_obj_t *lab = lv_obj_get_child(btn, 0);

    lv_obj_set_style_text_color(lab, ui_col(active ? COL_INK : COL_MUTED), 0);
    lv_obj_set_style_bg_color(line, ui_col(active ? COL_LIME : COL_BG), 0);
    lv_obj_set_style_bg_opa(line, active ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
}

static void switch_tab(uint8_t tab)
{
    uint8_t i;

    if (s_cur_tab == TAB_TIMER && tab != TAB_TIMER) {
        (void)deck_action(s_id_focus, DECK_ACT_PAUSE, NULL);
    }
    s_cur_tab = tab;
    for (i = 0; i < 3; i++) {
        bool act = (i == tab);
        style_tab_btn(i, act);
        if (s_tab_views[i] != NULL) {
            lv_obj_set_hidden(s_tab_views[i], !act);
        }
    }
}

static lv_obj_t *make_tab_btn(lv_obj_t *row, const char *name, uint8_t idx)
{
    lv_obj_t *btn = lv_button_create(row);
    lv_obj_t *lab;
    lv_obj_t *line;

    ui_strip(btn);
    ui_clickable(btn);
    lv_obj_set_size(btn, 70, 38);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lab = ui_label(btn, name, &ui_font_dm_11, COL_MUTED);
    lv_obj_set_style_text_letter_space(lab, 1, 0);

    line = lv_obj_create(btn);
    ui_strip(line);
    lv_obj_set_size(line, 44, 3);
    lv_obj_set_style_radius(line, 2, 0);
    lv_obj_set_style_bg_color(line, ui_col(COL_BG), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_TRANSP, 0);
    lv_obj_set_style_margin_top(line, 4, 0);

    s_tab_btns[idx] = btn;
    s_tab_lines[idx] = line;
    lv_obj_add_event_cb(btn, on_tab_click, LV_EVENT_SHORT_CLICKED, (void *)(uintptr_t)idx);
    return btn;
}

static lv_obj_t *build_tab_bar(lv_obj_t *root)
{
    lv_obj_t *bar = lv_obj_create(root);

    ui_strip(bar);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_height(bar, 42);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(bar, 38, 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_color(bar, ui_col(COL_LINE), 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);

    make_tab_btn(bar, "Timer", TAB_TIMER);
    make_tab_btn(bar, "Today", TAB_TODAY);
    make_tab_btn(bar, "Week", TAB_WEEK);
    return bar;
}

/* --------------------------------------------------------------------------
 * Tab 1: Timer View
 * -------------------------------------------------------------------------- */

static void build_orbit_face(lv_obj_t *orbit)
{
    lv_obj_t *face = lv_obj_create(orbit);
    lv_obj_t *clock;

    ui_strip(face);
    lv_obj_set_size(face, 192, 192);
    lv_obj_center(face);
    lv_obj_set_style_radius(face, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(face, ui_col(0x20221E), 0);
    lv_obj_set_style_bg_opa(face, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(face, 9, 0);
    lv_obj_set_style_border_color(face, ui_col(0x1C1E1A), 0);
    lv_obj_set_flex_flow(face, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(face, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(face, 4, 0);

    s_status = ui_label(face, "Ready to Focus", &ui_font_dm_14, COL_MUTED);

    clock = lv_obj_create(face);
    ui_strip(clock);
    lv_obj_set_size(clock, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(clock, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(clock, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(clock, 2, 0);
    lv_obj_set_style_translate_y(clock, 10, 0);
    s_min = ui_label(clock, "25", &ui_font_sg_48, COL_INK);
    ui_label(clock, ":", &ui_font_sg_48, COL_LIME);
    s_sec = ui_label(clock, "00", &ui_font_sg_48, COL_INK);

    s_session_sub = ui_label(face, "LONG BREAK\nIN 4", &ui_font_dm_14, 0x686C62);
    lv_obj_set_style_text_align(s_session_sub, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_letter_space(s_session_sub, 1, 0);
    lv_obj_set_style_translate_y(s_session_sub, 15, 0);
}

static void build_timer_orbit(lv_obj_t *wrap)
{
    s_arc = lv_arc_create(wrap);
    lv_obj_set_size(s_arc, 214, 214);
    lv_arc_set_rotation(s_arc, 270);
    lv_arc_set_bg_angles(s_arc, 0, 360);
    lv_arc_set_range(s_arc, 0, 360);
    lv_obj_remove_style(s_arc, NULL, LV_PART_KNOB);
    lv_obj_set_clickable(s_arc, false);
    lv_obj_set_style_arc_width(s_arc, 11, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_arc, ui_col(0x343730), LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_arc, 11, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_arc, ui_col(COL_LIME), LV_PART_INDICATOR);

    build_orbit_face(s_arc);
}

static void build_timer_tab(lv_obj_t *parent)
{
    lv_obj_t *view;
    lv_obj_t *wrap;
    lv_obj_t *actions;
    lv_obj_t *start;

    view = lv_obj_create(parent);
    ui_strip(view);
    lv_obj_set_size(view, lv_pct(100), lv_pct(100));
    lv_obj_align(view, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_pad_top(view, 9, 0);
    lv_obj_set_flex_flow(view, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(view, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    wrap = lv_obj_create(view);
    ui_strip(wrap);
    lv_obj_set_width(wrap, lv_pct(100));
    lv_obj_set_height(wrap, 250);
    lv_obj_set_flex_flow(wrap, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(wrap, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    build_timer_orbit(wrap);

    actions = lv_obj_create(view);
    ui_strip(actions);
    lv_obj_set_width(actions, lv_pct(100));
    lv_obj_set_height(actions, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(actions, 8, 0);
    lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(actions, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    start = lv_button_create(actions);
    ui_strip(start);
    ui_clickable(start);
    lv_obj_set_size(start, 164, 54);
    lv_obj_set_style_radius(start, 99, 0);
    lv_obj_set_style_bg_color(start, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(start, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(start, lv_color_hex(0xC4E55C), LV_STATE_PRESSED);
    lv_obj_set_style_opa(start, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_transform_scale(start, 246, LV_STATE_PRESSED);
    lv_obj_set_flex_flow(start, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(start, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(start, 8, 0);
    s_start_ico = ui_icon(start, &ui_ico_play, 25, COL_LIME_INK);
    s_start_lab = ui_label(start, "Start", &ui_font_dm_14, COL_LIME_INK);
    lv_obj_add_event_cb(start, on_toggle_run, LV_EVENT_SHORT_CLICKED, NULL);

    s_tab_views[TAB_TIMER] = view;
}

/* --------------------------------------------------------------------------
 * Ambient Full Mode View
 * -------------------------------------------------------------------------- */

static void build_full_overlay(void)
{
    lv_obj_t *o;
    lv_obj_t *split;
    lv_obj_t *min_box;
    lv_obj_t *sec_col;
    lv_obj_t *div;
    lv_obj_t *footer;
    lv_obj_t *prog_bg;

    o = lv_obj_create(lv_screen_active());
    ui_strip(o);
    lv_obj_set_clickable(o, true);
    lv_obj_set_size(o, 480, 480);
    lv_obj_align(o, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(o, ui_col(0x090A08), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(o, on_touch_focus, LV_EVENT_SHORT_CLICKED, NULL);

    split = lv_obj_create(o);
    ui_strip(split);
    lv_obj_set_size(split, 390, 150);
    lv_obj_set_flex_flow(split, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(split, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(split, 23, 0);

    min_box = lv_obj_create(split);
    ui_strip(min_box);
    lv_obj_set_size(min_box, 230, 150);
    s_full_min = ui_label(min_box, "25", &ui_font_sg_174, 0xF1F3ED);
    lv_obj_set_style_text_letter_space(s_full_min, -1, 0);
    lv_obj_center(s_full_min);

    div = lv_obj_create(split);
    ui_strip(div);
    lv_obj_set_size(div, 3, 116);
    lv_obj_set_style_radius(div, 2, 0);
    lv_obj_set_style_bg_color(div, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(div, LV_OPA_COVER, 0);

    sec_col = lv_obj_create(split);
    ui_strip(sec_col);
    lv_obj_set_size(sec_col, 110, LV_SIZE_CONTENT);
    lv_obj_set_style_min_width(sec_col, 110, 0);
    lv_obj_set_style_max_width(sec_col, 110, 0);
    lv_obj_set_flex_flow(sec_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(sec_col, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(sec_col, 4, 0);
    ui_label(sec_col, "SECONDS", &ui_font_dm_11, COL_MUTED);
    s_full_sec = ui_label(sec_col, "00", &ui_font_sg_68, COL_LIME);
    pin_two_digit_label(s_full_sec, &ui_font_sg_68);
    ui_label(sec_col, "REMAINING", &ui_font_dm_11, COL_MUTED);

    footer = lv_obj_create(o);
    ui_strip(footer);
    lv_obj_set_ignore_layout(footer, true);
    lv_obj_set_size(footer, 390, 20);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, -62);
    lv_obj_set_flex_flow(footer, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(footer, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    s_full_meta = ui_label(footer, "FOCUS SESSION 1", &ui_font_dm_11, COL_MUTED);
    ui_label(footer, "TAP TO RETURN", &ui_font_dm_11, COL_MUTED);

    prog_bg = lv_obj_create(o);
    ui_strip(prog_bg);
    lv_obj_set_ignore_layout(prog_bg, true);
    lv_obj_set_size(prog_bg, 390, 3);
    lv_obj_align(prog_bg, LV_ALIGN_BOTTOM_MID, 0, -38);
    lv_obj_set_style_radius(prog_bg, 2, 0);
    lv_obj_set_style_bg_color(prog_bg, ui_col(0x282B24), 0);
    lv_obj_set_style_bg_opa(prog_bg, LV_OPA_COVER, 0);

    s_full_bar = lv_obj_create(prog_bg);
    ui_strip(s_full_bar);
    lv_obj_set_size(s_full_bar, 0, 3);
    lv_obj_set_style_radius(s_full_bar, 2, 0);
    lv_obj_set_style_bg_color(s_full_bar, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(s_full_bar, LV_OPA_COVER, 0);

    lv_obj_set_hidden(o, true);
    s_full_overlay = o;
}

/* --------------------------------------------------------------------------
 * Tab 2: Today View
 * -------------------------------------------------------------------------- */

static lv_obj_t *make_stat_card(lv_obj_t *parent, const char *title, const char *val, const char *sub)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_t *t;

    ui_strip(card);
    ui_style_card(card);
    lv_obj_set_flex_grow(card, 1);
    lv_obj_set_height(card, 69);
    lv_obj_set_style_radius(card, 18, 0);
    lv_obj_set_style_pad_all(card, 10, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    t = ui_label(card, title, &ui_font_dm_11, COL_MUTED);
    lv_obj_set_style_text_letter_space(t, 1, 0);
    ui_label(card, val, &ui_font_sg_16, COL_INK);
    if (sub != NULL) {
        ui_label(card, sub, &ui_font_dm_11, COL_MUTED);
    }
    return card;
}

static void build_today_hero(lv_obj_t *view)
{
    lv_obj_t *hero = lv_obj_create(view);
    lv_obj_t *left;
    lv_obj_t *ring;
    lv_obj_t *sub_title;
    char buf[32];

    ui_strip(hero);
    lv_obj_set_width(hero, lv_pct(100));
    lv_obj_set_height(hero, 82);
    lv_obj_set_style_radius(hero, 20, 0);
    lv_obj_set_style_bg_color(hero, ui_col(0x20241B), 0);
    lv_obj_set_style_bg_opa(hero, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(hero, 1, 0);
    lv_obj_set_style_border_color(hero, ui_col(0x5F6C39), 0);
    lv_obj_set_style_pad_hor(hero, 14, 0);
    lv_obj_set_flex_flow(hero, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hero, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    left = lv_obj_create(hero);
    ui_strip(left);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(left, 2, 0);

    sub_title = ui_label(left, "FOCUSED TODAY", &ui_font_dm_11, COL_MUTED);
    lv_obj_set_style_text_letter_space(sub_title, 1, 0);

    snprintf(buf, sizeof(buf), "%uh %um", s_tracked_minutes / 60, s_tracked_minutes % 60);
    s_today_time = ui_label(left, buf, &ui_font_sg_27, COL_INK);

    snprintf(buf, sizeof(buf), "%u sessions completed", s_completed_sessions);
    s_today_sub = ui_label(left, buf, &ui_font_dm_11, COL_MUTED);

    ring = lv_arc_create(hero);
    lv_obj_set_size(ring, 59, 59);
    lv_arc_set_rotation(ring, 270);
    lv_arc_set_bg_angles(ring, 0, 360);
    lv_arc_set_range(ring, 0, 100);
    lv_arc_set_value(ring, (int32_t)((s_tracked_minutes * 100) / s_daily_goal));
    lv_obj_remove_style(ring, NULL, LV_PART_KNOB);
    lv_obj_set_clickable(ring, false);
    lv_obj_set_style_arc_width(ring, 5, LV_PART_MAIN);
    lv_obj_set_style_arc_color(ring, ui_col(0x3D4038), LV_PART_MAIN);
    lv_obj_set_style_arc_width(ring, 5, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(ring, ui_col(COL_LIME), LV_PART_INDICATOR);
    s_today_goal_arc = ring;

    {
        lv_obj_t *inner = lv_obj_create(ring);
        ui_strip(inner);
        lv_obj_set_size(inner, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_center(inner);
        lv_obj_set_flex_flow(inner, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(inner, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

        snprintf(buf, sizeof(buf), "%u%%", (s_tracked_minutes * 100) / s_daily_goal);
        s_today_goal_pct = ui_label(inner, buf, &ui_font_sg_12, COL_INK);
        ui_label(inner, "GOAL", &ui_font_dm_11, COL_MUTED);
    }
}

static void add_recent_session_row(lv_obj_t *block, uint8_t index)
{
    lv_obj_t *row = lv_obj_create(block);
    lv_obj_t *ico_wrap;
    lv_obj_t *col;

    ui_strip(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 41);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    ico_wrap = lv_obj_create(row);
    ui_strip(ico_wrap);
    lv_obj_set_size(ico_wrap, 25, 25);
    lv_obj_set_style_radius(ico_wrap, 9, 0);
    lv_obj_set_style_bg_color(ico_wrap, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(ico_wrap, LV_OPA_COVER, 0);
    {
        lv_obj_t *ico = ui_icon(ico_wrap, &ui_ico_check, 14, COL_LIME_INK);
        lv_obj_center(ico);
    }

    col = lv_obj_create(row);
    ui_strip(col);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_height(col, LV_SIZE_CONTENT);
    lv_obj_set_style_margin_left(col, 10, 0);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 1, 0);
    ui_label(col, "Focus session", &ui_font_dm_11, COL_INK);
    s_recent_times[index] = ui_label(col, "--:--", &ui_font_dm_11, COL_MUTED);

    s_recent_durations[index] = ui_label(row, "0 min", &ui_font_dm_11, COL_INK);
    s_recent_rows[index] = row;
    lv_obj_set_hidden(row, true);
}

static void build_recent_sessions(lv_obj_t *view)
{
    lv_obj_t *block = lv_obj_create(view);
    lv_obj_t *head;
    char buf[32];

    ui_strip(block);
    ui_style_card(block);
    lv_obj_set_width(block, lv_pct(100));
    lv_obj_set_height(block, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(block, 20, 0);
    lv_obj_set_style_pad_all(block, 12, 0);
    lv_obj_set_flex_flow(block, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(block, 6, 0);

    head = lv_obj_create(block);
    ui_strip(head);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_set_height(head, 22);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_label(head, "Recent sessions", &ui_font_dm_11, COL_MUTED);
    snprintf(buf, sizeof(buf), "%u min goal", s_daily_goal);
    s_recent_goal = ui_label(head, buf, &ui_font_dm_11, COL_INK);

    add_recent_session_row(block, 0);
    add_recent_session_row(block, 1);
    add_recent_session_row(block, 2);
}

static void build_today_tab(lv_obj_t *parent)
{
    lv_obj_t *view = lv_obj_create(parent);
    lv_obj_t *m_row;

    ui_strip(view);
    lv_obj_set_size(view, lv_pct(100), lv_pct(100));
    lv_obj_align(view, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_flex_flow(view, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(view, 10, 0);
    lv_obj_set_style_pad_row(view, 10, 0);
    enable_vertical_scroll(view);
    lv_obj_set_hidden(view, true);

    build_today_hero(view);

    m_row = lv_obj_create(view);
    ui_strip(m_row);
    lv_obj_set_width(m_row, lv_pct(100));
    lv_obj_set_height(m_row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(m_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(m_row, 10, 0);
    {
        lv_obj_t *card = make_stat_card(m_row, "CURRENT STREAK", "0 days", "This week");
        s_today_streak = lv_obj_get_child(card, 1);
    }
    {
        lv_obj_t *card = make_stat_card(m_row, "BEST SESSION", "0 min", "None today");
        s_today_best = lv_obj_get_child(card, 1);
        s_today_best_sub = lv_obj_get_child(card, 2);
    }

    build_recent_sessions(view);
    s_tab_views[TAB_TODAY] = view;
}

/* --------------------------------------------------------------------------
 * Tab 3: Week View
 * -------------------------------------------------------------------------- */

static uint16_t s_week_minutes[7];
static const char * const s_week_days[7] = { "M", "T", "W", "T", "F", "S", "S" };

static void build_week_summary(lv_obj_t *view)
{
    lv_obj_t *card = lv_obj_create(view);
    lv_obj_t *left;
    lv_obj_t *sub_title;
    uint16_t tot = 0;
    uint8_t i;
    char buf[32];

    for (i = 0; i < 7; i++) {
        tot += (i == 4 ? s_tracked_minutes : s_week_minutes[i]);
    }

    ui_strip(card);
    ui_style_card(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 68);
    lv_obj_set_style_radius(card, 20, 0);
    lv_obj_set_style_pad_hor(card, 14, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    left = lv_obj_create(card);
    ui_strip(left);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);

    sub_title = ui_label(left, "THIS WEEK", &ui_font_dm_11, COL_MUTED);
    lv_obj_set_style_text_letter_space(sub_title, 1, 0);

    snprintf(buf, sizeof(buf), "%uh %um", tot / 60, tot % 60);
    s_week_time = ui_label(left, buf, &ui_font_sg_27, COL_INK);

    {
        lv_obj_t *badge = lv_obj_create(card);
        ui_strip(badge);
        lv_obj_set_size(badge, LV_SIZE_CONTENT, 25);
        lv_obj_set_style_pad_hor(badge, 8, 0);
        lv_obj_set_style_radius(badge, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(badge, ui_col(0x303825), 0);
        lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
        lv_obj_set_flex_flow(badge, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(badge, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        ui_label(badge, "Current week", &ui_font_dm_11, COL_LIME);
    }
}

static void build_week_chart(lv_obj_t *view)
{
    lv_obj_t *card = lv_obj_create(view);
    uint8_t i;

    ui_strip(card);
    ui_style_card(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 128);
    lv_obj_set_style_radius(card, 19, 0);
    lv_obj_set_style_pad_all(card, 10, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    for (i = 0; i < 7; i++) {
        lv_obj_t *col = lv_obj_create(card);
        lv_obj_t *bar_wrap;
        lv_obj_t *bar;
        bool is_today = (i == 4);
        uint16_t m = is_today ? s_tracked_minutes : s_week_minutes[i];
        int h = (m * 70) / 130;
        if (h < 5) {
            h = 5;
        }

        ui_strip(col);
        lv_obj_set_size(col, 32, 108);
        lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(col, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

        bar_wrap = lv_obj_create(col);
        ui_strip(bar_wrap);
        lv_obj_set_size(bar_wrap, 16, 80);
        lv_obj_set_flex_flow(bar_wrap, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(bar_wrap, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

        bar = lv_obj_create(bar_wrap);
        ui_strip(bar);
        lv_obj_set_size(bar, 16, h);
        lv_obj_set_style_radius(bar, 4, 0);
        lv_obj_set_style_bg_color(bar, ui_col(is_today ? COL_LIME : 0x55594F), 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        s_week_bars[i] = bar;

        ui_label(col, s_week_days[i], &ui_font_dm_11, is_today ? COL_LIME : COL_MUTED);
    }
}

static void build_weekly_goal(lv_obj_t *view)
{
    lv_obj_t *card = lv_obj_create(view);
    lv_obj_t *head;
    lv_obj_t *track;
    uint16_t tot = 0;
    uint8_t i;
    char buf[32];

    for (i = 0; i < 7; i++) {
        tot += (i == 4 ? s_tracked_minutes : s_week_minutes[i]);
    }

    ui_strip(card);
    ui_style_card(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(card, 16, 0);
    lv_obj_set_style_pad_all(card, 10, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, 6, 0);

    head = lv_obj_create(card);
    ui_strip(head);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_set_height(head, 20);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_label(head, "Weekly goal", &ui_font_dm_11, COL_MUTED);

    snprintf(buf, sizeof(buf), "%u / 600 min", tot);
    s_week_goal_lab = ui_label(head, buf, &ui_font_dm_11, COL_INK);

    track = lv_obj_create(card);
    ui_strip(track);
    lv_obj_set_size(track, lv_pct(100), 6);
    lv_obj_set_style_radius(track, 3, 0);
    lv_obj_set_style_bg_color(track, ui_col(0x32352E), 0);
    lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);

    s_week_goal_bar = lv_obj_create(track);
    ui_strip(s_week_goal_bar);
    lv_obj_set_size(s_week_goal_bar, (tot * 100) / 600 > 100 ? lv_pct(100) : lv_pct((tot * 100) / 600), 6);
    lv_obj_set_style_radius(s_week_goal_bar, 3, 0);
    lv_obj_set_style_bg_color(s_week_goal_bar, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(s_week_goal_bar, LV_OPA_COVER, 0);
}

static void build_week_tab(lv_obj_t *parent)
{
    lv_obj_t *view = lv_obj_create(parent);
    lv_obj_t *m_row;
    uint16_t total = 0;
    uint8_t i;
    char average[24];

    for (i = 0; i < 7; i++) {
        total += (i == 4 ? s_tracked_minutes : s_week_minutes[i]);
    }
    snprintf(average, sizeof(average), "%u min", (total + 3) / 7);

    ui_strip(view);
    lv_obj_set_size(view, lv_pct(100), lv_pct(100));
    lv_obj_align(view, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_flex_flow(view, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(view, 10, 0);
    lv_obj_set_style_pad_row(view, 10, 0);
    enable_vertical_scroll(view);
    lv_obj_set_hidden(view, true);

    build_week_summary(view);
    build_week_chart(view);
    build_weekly_goal(view);

    m_row = lv_obj_create(view);
    ui_strip(m_row);
    lv_obj_set_width(m_row, lv_pct(100));
    lv_obj_set_height(m_row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(m_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(m_row, 10, 0);
    {
        lv_obj_t *card = make_stat_card(m_row, "DAILY AVERAGE", average, NULL);
        s_week_avg = lv_obj_get_child(card, 1);
    }
    {
        lv_obj_t *card = make_stat_card(m_row, "BEST DAY", "None", NULL);
        s_week_best = lv_obj_get_child(card, 1);
    }

    s_tab_views[TAB_WEEK] = view;
}

/* --------------------------------------------------------------------------
 * Main Focus Entry / Poll / Exit
 * -------------------------------------------------------------------------- */

static void enter_focus(lv_obj_t *root)
{
    lv_obj_t *content;

    s_id_focus = deck_create(DECK_TYPE_FOCUS, "Focus");
    ui_title_bar_action(root, "POMODORO", "Focus", on_back_home, &ui_ico_settings, on_open_settings);

    build_tab_bar(root);

    content = lv_obj_create(root);
    ui_strip(content);
    lv_obj_set_width(content, lv_pct(100));
    lv_obj_set_flex_grow(content, 1);

    build_timer_tab(content);
    build_today_tab(content);
    build_week_tab(content);

    build_full_overlay();

    s_seq = 0;
    s_stats_valid = false;
    reset_idle();
    switch_tab(s_cur_tab);
    poll_focus();
}

static bool fill_expected_days(uint32_t week, uint32_t expected_days[7])
{
    return deck_focus_week_days(week, expected_days);
}

static void paint_focus_stats(const deck_focus_attr_t *f)
{
    time_t now = time(NULL);
#ifdef UI_SIM
    if (s_test_now != 0) now = s_test_now;
#endif
    const deck_focus_day_t *today = NULL;
    uint32_t week;
    uint16_t total = 0;
    uint16_t max_day = 0;
    uint32_t expected_days[7];
    uint32_t today_key;
    uint8_t best_day = 0;
    uint8_t day_index = 255;
    uint8_t streak = 0;
    uint8_t i;
    char buf[48];
    static const char *const names[7] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};

    memset(expected_days, 0, sizeof(expected_days));
    today_key = 0;
    week = f->history.week_key;
    if (now >= DECK_TIME_MIN_VALID) {
        today_key = deck_focus_date_key(now);
        week = deck_focus_week_key(now);
        if (week < 20200101u) {
            week = f->history.week_key;
        }
    }
    (void)fill_expected_days(week, expected_days);
    for (i = 0; i < 7; i++) {
        if (expected_days[i] == today_key && today_key != 0) {
            day_index = i;
            break;
        }
    }
    if (s_stats_valid && s_painted_date == today_key &&
        s_painted_goal == f->settings.daily_goal_min &&
        memcmp(&s_painted_history, &f->history, sizeof(f->history)) == 0) return;
    s_painted_date = today_key;
    if (day_index < 7 && f->history.week_key == week &&
            f->history.days[day_index].date_key == expected_days[day_index]) {
        today = &f->history.days[day_index];
    }
    s_tracked_minutes = today != NULL ? today->minutes : 0;
    s_completed_sessions = today != NULL ? today->sessions : 0;

    snprintf(buf, sizeof(buf), "%uh %um", s_tracked_minutes / 60, s_tracked_minutes % 60);
    lv_label_set_text(s_today_time, buf);
    snprintf(buf, sizeof(buf), "%u sessions completed", s_completed_sessions);
    lv_label_set_text(s_today_sub, buf);
    snprintf(buf, sizeof(buf), "%u%%", (unsigned)(s_tracked_minutes * 100u / f->settings.daily_goal_min));
    lv_label_set_text(s_today_goal_pct, buf);
    lv_arc_set_value(s_today_goal_arc, (int32_t)(s_tracked_minutes >= f->settings.daily_goal_min ?
                      100 : s_tracked_minutes * 100u / f->settings.daily_goal_min));
    snprintf(buf, sizeof(buf), "%u min goal", f->settings.daily_goal_min);
    lv_label_set_text(s_recent_goal, buf);

    for (i = 0; i < 7; i++) {
        uint16_t min = f->history.week_key == week &&
                       f->history.days[i].date_key == expected_days[i] ?
                       f->history.days[i].minutes : 0;
        s_week_minutes[i] = min;
        total += min;
        if (min > max_day) { max_day = min; best_day = i; }
    }
    for (i = day_index + 1; i > 0; i--) {
        if (s_week_minutes[i - 1] == 0) {
            if (i == day_index + 1) continue;
            break;
        }
        streak++;
    }
    snprintf(buf, sizeof(buf), "%u days", streak);
    lv_label_set_text(s_today_streak, buf);
    snprintf(buf, sizeof(buf), "%u min", today != NULL ? today->best_minutes : 0);
    lv_label_set_text(s_today_best, buf);
    if (today != NULL && today->best_minutes != 0)
        snprintf(buf, sizeof(buf), "Today at %02u:%02u", today->best_hhmm / 100, today->best_hhmm % 100);
    else snprintf(buf, sizeof(buf), "None today");
    lv_label_set_text(s_today_best_sub, buf);

    for (i = 0; i < 3; i++) {
        bool show = f->history.week_key == week && i < f->history.recent_count;
        bool date_found = false;
        for (uint8_t d = 0; d < 7; d++)
            if (f->history.recent[i].date_key == expected_days[d]) date_found = true;
        show = show && date_found;
        lv_obj_set_hidden(s_recent_rows[i], !show);
        if (!show) continue;
        snprintf(buf, sizeof(buf), "%02u:%02u", f->history.recent[i].hhmm / 100,
                 f->history.recent[i].hhmm % 100);
        lv_label_set_text(s_recent_times[i], buf);
        snprintf(buf, sizeof(buf), "%u min", f->history.recent[i].minutes);
        lv_label_set_text(s_recent_durations[i], buf);
    }

    snprintf(buf, sizeof(buf), "%uh %um", total / 60, total % 60);
    lv_label_set_text(s_week_time, buf);
    snprintf(buf, sizeof(buf), "%u / 600 min", total);
    lv_label_set_text(s_week_goal_lab, buf);
    lv_obj_set_width(s_week_goal_bar, lv_pct(total >= 600 ? 100 : total * 100u / 600u));
    snprintf(buf, sizeof(buf), "%u min", (unsigned)((total + 3) / 7));
    lv_label_set_text(s_week_avg, buf);
    lv_label_set_text(s_week_best, max_day == 0 ? "None" : names[best_day]);
    for (i = 0; i < 7; i++) {
        int h = max_day == 0 ? 5 : (s_week_minutes[i] * 70 / max_day);
        if (h < 5) h = 5;
        lv_obj_set_height(s_week_bars[i], h);
        lv_obj_set_style_bg_color(s_week_bars[i], ui_col(i == day_index ? COL_LIME : 0x55594F), 0);
    }
    s_painted_history = f->history;
    s_painted_goal = f->settings.daily_goal_min;
    s_stats_valid = true;
}

static void poll_focus(void)
{
    deck_obj_t fo;
    char buf[32];
    int32_t ang;
    const char *st;
    const char *go;
    const lv_image_dsc_t *ico;
    const deck_focus_attr_t *f;

    if (s_min == NULL || !deck_get_obj(s_id_focus, &fo)) {
        return;
    }
    f = &fo.attr.focus;
    s_session_length = f->settings.work_min;
    s_daily_goal = f->settings.daily_goal_min;
    s_auto_break = f->settings.auto_start_breaks;

    if ((!f->timer.run || f->timer.phase != DECK_FOCUS_WORK) && s_full_mode) {
        s_full_mode = false;
        s_seq = 0;
        if (s_full_overlay != NULL) {
            lv_obj_set_hidden(s_full_overlay, true);
        }
    }

    /* Check idle timeout for full mode (10s running in timer tab) */
    if (f->timer.run && f->timer.phase == DECK_FOCUS_WORK &&
        s_cur_tab == TAB_TIMER && !s_full_mode) {
        if (lv_tick_elaps(s_last_touch_ticks) > 10000) {
            s_full_mode = true;
            s_seq = 0;
            if (s_full_overlay != NULL) {
                lv_obj_set_hidden(s_full_overlay, false);
            }
        }
    }

    if (!s_full_mode) {
        paint_focus_stats(f);
    }
    if (fo.seq == s_seq) {
        return;
    }
    s_seq = fo.seq;

    snprintf(buf, sizeof(buf), "%02u", f->timer.remain_s / 60);
    if (s_full_mode) {
        if (s_full_min != NULL) {
            lv_label_set_text(s_full_min, buf);
        }
    } else {
        lv_label_set_text(s_min, buf);
    }

    snprintf(buf, sizeof(buf), "%02u", f->timer.remain_s % 60);
    if (s_full_mode) {
        if (s_full_sec != NULL) {
            lv_label_set_text(s_full_sec, buf);
        }
    } else {
        lv_label_set_text(s_sec, buf);
    }

    if (s_full_mode) {
        if (s_full_bar != NULL && f->timer.len_s > 0) {
            int w = ((f->timer.len_s - f->timer.remain_s) * 390) / f->timer.len_s;
            lv_obj_set_width(s_full_bar, w);
        }
        if (s_full_meta != NULL) {
            snprintf(buf, sizeof(buf), "FOCUS SESSION %u",
                     (unsigned)f->history.cycle_position + 1);
            lv_label_set_text(s_full_meta, buf);
        }
        return;
    }

    if (f->timer.len_s == 0) {
        ang = 0;
    } else {
        ang = (int32_t)((360u * f->timer.remain_s) / f->timer.len_s);
    }
    lv_arc_set_value(s_arc, ang);

    if (f->timer.phase != DECK_FOCUS_WORK) {
        st = f->timer.phase == DECK_FOCUS_LONG_BREAK ? "Long break" : "Short break";
        go = f->timer.run ? "Pause" : "Start";
        ico = f->timer.run ? &ui_ico_pause : &ui_ico_play;
    } else if (f->timer.run) {
        st = "Stay Focused";
        go = "Pause";
        ico = &ui_ico_pause;
    } else if (f->timer.remain_s == 0) {
        st = "Nice work";
        go = "Again";
        ico = &ui_ico_play;
    } else if (f->timer.remain_s < f->timer.len_s) {
        st = "Paused";
        go = "Resume";
        ico = &ui_ico_play;
    } else {
        st = "Ready to Focus";
        go = "Start";
        ico = &ui_ico_play;
    }
    lv_label_set_text(s_status, st);
    lv_label_set_text(s_start_lab, go);
    lv_image_set_src(s_start_ico, ico);

    snprintf(buf, sizeof(buf), "LONG BREAK\nIN %u", 4u - (unsigned)f->history.cycle_position);
    lv_label_set_text(s_session_sub, buf);
}

static void exit_focus(void)
{
    if (s_cur_tab == TAB_TIMER) {
        (void)deck_action(s_id_focus, DECK_ACT_PAUSE, NULL);
    }
    s_stats_valid = false;
    if (s_full_overlay != NULL) {
        lv_obj_delete(s_full_overlay);
    }
    s_arc = NULL;
    s_status = NULL;
    s_min = NULL;
    s_sec = NULL;
    s_session_sub = NULL;
    s_start_ico = NULL;
    s_start_lab = NULL;
    s_full_overlay = NULL;
    s_full_min = NULL;
    s_full_sec = NULL;
    s_full_meta = NULL;
    s_full_bar = NULL;
    s_today_time = NULL;
    s_today_sub = NULL;
    s_today_goal_pct = NULL;
    s_today_goal_arc = NULL;
    s_today_streak = NULL;
    s_today_best = NULL;
    s_today_best_sub = NULL;
    s_recent_goal = NULL;
    for (uint8_t i = 0; i < 3; i++) {
        s_recent_rows[i] = NULL;
        s_recent_times[i] = NULL;
        s_recent_durations[i] = NULL;
    }
    s_week_time = NULL;
    s_week_goal_lab = NULL;
    s_week_goal_bar = NULL;
    s_week_avg = NULL;
    s_week_best = NULL;
    for (uint8_t i = 0; i < 7; i++) s_week_bars[i] = NULL;
    s_tab_btns[0] = s_tab_btns[1] = s_tab_btns[2] = NULL;
    s_tab_lines[0] = s_tab_lines[1] = s_tab_lines[2] = NULL;
    s_tab_views[0] = s_tab_views[1] = s_tab_views[2] = NULL;
}

/* --------------------------------------------------------------------------
 * Focus Settings Screen (STATE_FOCUS_SETTINGS)
 * -------------------------------------------------------------------------- */

static void update_settings_labels(void)
{
    char buf[48];

    if (s_routine_val != NULL) {
        snprintf(buf, sizeof(buf), "%u / 5 / 15", s_session_length);
        lv_label_set_text(s_routine_val, buf);
    }
    if (s_goal_val != NULL) {
        snprintf(buf, sizeof(buf), "%u min", s_daily_goal);
        lv_label_set_text(s_goal_val, buf);
    }
    if (s_goal_sub != NULL) {
        snprintf(buf, sizeof(buf), "%uh %um per day", s_daily_goal / 60, s_daily_goal % 60);
        lv_label_set_text(s_goal_sub, buf);
    }
}

static void style_dur_btn(lv_obj_t *btn, bool selected)
{
    lv_obj_t *lab = lv_obj_get_child(btn, 0);

    lv_obj_set_style_bg_color(btn, ui_col(selected ? COL_LIME : COL_CARD), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, ui_col(selected ? COL_LIME : COL_LINE), 0);
    lv_obj_set_style_text_color(lab, ui_col(selected ? COL_LIME_INK : COL_MUTED), 0);
}

static void on_dur_select(lv_event_t *e)
{
    uint16_t min = (uint16_t)(uintptr_t)lv_event_get_user_data(e);
    deck_act_arg_t arg = { .u8 = (uint8_t)min };

    if (!deck_action(s_id_focus, DECK_ACT_FOCUS_SET_DURATION, &arg)) return;
    s_session_length = min;

    style_dur_btn(s_dur_btns[0], min == 15);
    style_dur_btn(s_dur_btns[1], min == 25);
    style_dur_btn(s_dur_btns[2], min == 45);
    update_settings_labels();
}

static void on_goal_nudge(lv_event_t *e)
{
    int diff = (int)(intptr_t)lv_event_get_user_data(e);
    int next = (int)s_daily_goal + diff;

    if (next < 30) {
        next = 30;
    } else if (next > 480) {
        next = 480;
    }
    deck_act_arg_t arg = { .u16 = (uint16_t)next };
    if (!deck_action(s_id_focus, DECK_ACT_FOCUS_SET_DAILY_GOAL, &arg)) return;
    s_daily_goal = (uint16_t)next;
    update_settings_labels();
}

static void on_auto_break_toggle(lv_event_t *e)
{
    (void)e;
    deck_act_arg_t arg = { .b = !s_auto_break };
    if (!deck_action(s_id_focus, DECK_ACT_FOCUS_SET_AUTO_BREAK, &arg)) return;
    s_auto_break = arg.b;
    if (s_break_sw != NULL) {
        lv_obj_set_style_bg_color(s_break_sw, ui_col(s_auto_break ? COL_LIME : 0x4A4D46), 0);
    }
    if (s_break_knob != NULL) {
        lv_obj_set_style_bg_color(s_break_knob, ui_col(s_auto_break ? COL_LIME_INK : 0xA9ADA4), 0);
        lv_obj_align(s_break_knob, LV_ALIGN_LEFT_MID, s_auto_break ? 23 : 3, 0);
    }
}

static void build_routine_hero(lv_obj_t *list)
{
    lv_obj_t *hero = lv_obj_create(list);
    lv_obj_t *col;
    lv_obj_t *sub;
    char buf[32];

    ui_strip(hero);
    ui_style_card(hero);
    lv_obj_set_width(hero, lv_pct(100));
    lv_obj_set_height(hero, 76);
    lv_obj_set_style_radius(hero, 20, 0);
    lv_obj_set_style_pad_hor(hero, 14, 0);
    lv_obj_set_flex_flow(hero, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hero, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(hero, 12, 0);

    ui_icon(hero, &ui_ico_focus, 31, COL_LIME);

    col = lv_obj_create(hero);
    ui_strip(col);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_height(col, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);

    sub = ui_label(col, "YOUR ROUTINE", &ui_font_dm_11, COL_MUTED);
    lv_obj_set_style_text_letter_space(sub, 1, 0);

    snprintf(buf, sizeof(buf), "%u / 5 / 15", s_session_length);
    s_routine_val = ui_label(col, buf, &ui_font_sg_16, COL_INK);

    ui_label(col, "Focus - Short Break - Long Break", &ui_font_dm_11, COL_MUTED);
}

static lv_obj_t *make_dur_btn(lv_obj_t *row, uint16_t min)
{
    lv_obj_t *btn = lv_button_create(row);
    char buf[16];
    lv_obj_t *lab;

    ui_strip(btn);
    ui_clickable(btn);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_height(btn, 43);
    lv_obj_set_style_radius(btn, 14, 0);
    lv_obj_set_style_border_width(btn, 1, 0);

    snprintf(buf, sizeof(buf), "%u min", min);
    lab = ui_label(btn, buf, &ui_font_dm_11, COL_MUTED);
    lv_obj_center(lab);

    style_dur_btn(btn, s_session_length == min);
    lv_obj_add_event_cb(btn, on_dur_select, LV_EVENT_SHORT_CLICKED, (void *)(uintptr_t)min);
    return btn;
}

static void build_duration_options(lv_obj_t *list)
{
    lv_obj_t *row;

    ui_label(list, "Focus duration", &ui_font_dm_11, COL_MUTED);

    row = lv_obj_create(list);
    ui_strip(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, 7, 0);

    s_dur_btns[0] = make_dur_btn(row, 15);
    s_dur_btns[1] = make_dur_btn(row, 25);
    s_dur_btns[2] = make_dur_btn(row, 45);
}

static void build_goal_stepper(lv_obj_t *list)
{
    lv_obj_t *card;
    lv_obj_t *btn_minus;
    lv_obj_t *btn_plus;
    lv_obj_t *mid;
    char buf[32];

    ui_label(list, "Daily goal", &ui_font_dm_11, COL_MUTED);

    card = lv_obj_create(list);
    ui_strip(card);
    ui_style_card(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 65);
    lv_obj_set_style_radius(card, 18, 0);
    lv_obj_set_style_pad_all(card, 8, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    btn_minus = ui_icon_btn(card, &ui_ico_minus, on_goal_nudge, (void *)(intptr_t)-30);
    lv_obj_set_size(btn_minus, 42, 42);
    lv_obj_set_style_radius(btn_minus, 13, 0);
    lv_obj_set_style_bg_color(btn_minus, ui_col(0x32352E), 0);

    mid = lv_obj_create(card);
    ui_strip(mid);
    lv_obj_set_size(mid, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    snprintf(buf, sizeof(buf), "%u min", s_daily_goal);
    s_goal_val = ui_label(mid, buf, &ui_font_sg_16, COL_INK);

    snprintf(buf, sizeof(buf), "%uh %um per day", s_daily_goal / 60, s_daily_goal % 60);
    s_goal_sub = ui_label(mid, buf, &ui_font_dm_11, COL_MUTED);

    btn_plus = ui_icon_btn(card, &ui_ico_plus, on_goal_nudge, (void *)(intptr_t)+30);
    lv_obj_set_size(btn_plus, 42, 42);
    lv_obj_set_style_radius(btn_plus, 13, 0);
    lv_obj_set_style_bg_color(btn_plus, ui_col(0x32352E), 0);
}

static void build_auto_break_toggle(lv_obj_t *list)
{
    lv_obj_t *card = lv_button_create(list);
    lv_obj_t *sym;
    lv_obj_t *mid;

    ui_strip(card);
    ui_clickable(card);
    ui_style_card(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 69);
    lv_obj_set_style_radius(card, 18, 0);
    lv_obj_set_style_pad_hor(card, 12, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    sym = lv_obj_create(card);
    ui_strip(sym);
    lv_obj_set_size(sym, 38, 38);
    lv_obj_set_style_radius(sym, 12, 0);
    lv_obj_set_style_bg_color(sym, ui_col(0x2E3228), 0);
    lv_obj_set_style_bg_opa(sym, LV_OPA_COVER, 0);
    {
        lv_obj_t *ico = ui_icon(sym, &ui_ico_clock, 20, COL_INK);
        lv_obj_center(ico);
    }

    mid = lv_obj_create(card);
    ui_strip(mid);
    lv_obj_set_flex_grow(mid, 1);
    lv_obj_set_height(mid, LV_SIZE_CONTENT);
    lv_obj_set_style_margin_left(mid, 10, 0);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
    ui_label(mid, "Auto-start breaks", &ui_font_dm_11, COL_INK);
    ui_label(mid, "Begin breaks after focus ends", &ui_font_dm_11, COL_MUTED);

    s_break_sw = lv_obj_create(card);
    ui_strip(s_break_sw);
    lv_obj_set_size(s_break_sw, 44, 26);
    lv_obj_set_style_radius(s_break_sw, 99, 0);
    lv_obj_set_style_bg_color(s_break_sw, ui_col(s_auto_break ? COL_LIME : 0x4A4D46), 0);
    lv_obj_set_style_bg_opa(s_break_sw, LV_OPA_COVER, 0);

    s_break_knob = lv_obj_create(s_break_sw);
    ui_strip(s_break_knob);
    lv_obj_set_size(s_break_knob, 17, 17);
    lv_obj_set_style_radius(s_break_knob, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_break_knob, ui_col(s_auto_break ? COL_LIME_INK : 0xA9ADA4), 0);
    lv_obj_set_style_bg_opa(s_break_knob, LV_OPA_COVER, 0);
    lv_obj_align(s_break_knob, LV_ALIGN_LEFT_MID, s_auto_break ? 23 : 3, 0);

    lv_obj_add_event_cb(card, on_auto_break_toggle, LV_EVENT_SHORT_CLICKED, NULL);
}

static void enter_focus_settings(lv_obj_t *root)
{
    lv_obj_t *list;
    deck_obj_t fo;

    s_id_focus = deck_create(DECK_TYPE_FOCUS, "Focus");
    if (deck_get_obj(s_id_focus, &fo)) {
        s_session_length = fo.attr.focus.settings.work_min;
        s_daily_goal = fo.attr.focus.settings.daily_goal_min;
        s_auto_break = fo.attr.focus.settings.auto_start_breaks;
    }

    ui_title_bar_back(root, "POMODORO", "Focus Settings", on_back_focus);

    list = lv_obj_create(root);
    ui_strip(list);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_height(list, 350);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_margin_top(list, 12, 0);
    lv_obj_set_style_pad_bottom(list, 8, 0);
    lv_obj_set_style_pad_row(list, 9, 0);
    enable_vertical_scroll(list);

    build_routine_hero(list);
    build_duration_options(list);
    build_goal_stepper(list);
    build_auto_break_toggle(list);

    update_settings_labels();
}

static void exit_focus_settings(void)
{
    s_routine_val = NULL;
    s_dur_btns[0] = s_dur_btns[1] = s_dur_btns[2] = NULL;
    s_goal_val = NULL;
    s_goal_sub = NULL;
    s_break_sw = NULL;
    s_break_knob = NULL;
}

/* --------------------------------------------------------------------------
 * Registration
 * -------------------------------------------------------------------------- */

void scr_focus_reg(void)
{
    static const ui_scr_ops_t ops_focus = {
        .state = STATE_FOCUS,
        .on_entry = enter_focus,
        .on_do = poll_focus,
        .on_exit = exit_focus,
    };
    static const ui_scr_ops_t ops_settings = {
        .state = STATE_FOCUS_SETTINGS,
        .on_entry = enter_focus_settings,
        .on_do = NULL,
        .on_exit = exit_focus_settings,
    };
    ui_scr_reg(&ops_focus);
    ui_scr_reg(&ops_settings);
}
