#include "ui_scr.h"

#include "deck/deck.h"
#include "ui_focus_art.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* Focus screens in the voyage style (figma/src/App.tsx: Focus Voyage / Logbook / Chart tabs,
   full-screen chart timer, and the Voyage plan settings). One focus session is a "leg";
   four legs end at the harbour (long break). */

#define TAB_TIMER 0
#define TAB_TODAY 1
#define TAB_WEEK  2

#define DIAL_SIZE   214
#define DIAL_R      92
#define WEEK_GOAL_MIN 600u
#define COURSE_ISLANDS 8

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

/* Voyage (timer) widgets */
static lv_obj_t *s_arc;          /* coral wake arc on the route ring */
static lv_obj_t *s_dial;
static lv_obj_t *s_ship;
static lv_obj_t *s_status;
static lv_obj_t *s_min;
static lv_obj_t *s_sec;
static lv_obj_t *s_session_sub; /* "LEG 2 OF 4" */
static lv_obj_t *s_isles[4];
static lv_obj_t *s_start_ico;
static lv_obj_t *s_start_lab;

/* Full-screen chart widgets */
#define CHART_DASHES_MAX 96
static lv_obj_t *s_full_overlay;
static lv_obj_t *s_full_digits[4];
static lv_obj_t *s_full_colon;
static lv_obj_t *s_full_meta;   /* "Leg 2 of 4 - bound for Teacup Rock" */
static lv_obj_t *s_full_ship;
static lv_obj_t *s_full_stops[UI_FOCUS_CHART_STOPS];
static lv_obj_t *s_full_route;
static lv_point_precise_t s_full_dash_pts[CHART_DASHES_MAX][2];
static uint8_t s_full_dash_leg[CHART_DASHES_MAX];
static float s_full_dash_t[CHART_DASHES_MAX];
static uint8_t s_full_dash_count;
static uint8_t s_full_leg;
static float s_full_sailed;

/* Logbook (today) widgets */
static lv_obj_t *s_today_time;   /* "2h" */
static lv_obj_t *s_today_mins;   /* "05m" */
static lv_obj_t *s_today_sub;
static lv_obj_t *s_today_goal_pct;
static lv_obj_t *s_today_chest;
static lv_obj_t *s_course_isles[COURSE_ISLANDS];
static lv_obj_t *s_course_nums[COURSE_ISLANDS];
static lv_obj_t *s_today_streak;
static lv_obj_t *s_today_best;
static lv_obj_t *s_today_best_sub;
static lv_obj_t *s_recent_rows[3];
static lv_obj_t *s_recent_times[3];
static lv_obj_t *s_recent_durations[3];
static lv_obj_t *s_recent_legs[3];
static lv_obj_t *s_recent_goal;

/* Chart (week) widgets */
static lv_obj_t *s_week_time;
static lv_obj_t *s_week_legs;
static lv_obj_t *s_week_goal_lab;
static lv_obj_t *s_week_goal_bar;
static lv_obj_t *s_week_goal_ship;
static lv_obj_t *s_week_bars[7];
static lv_obj_t *s_week_tracks[7];
static lv_obj_t *s_week_nums[7];
static lv_obj_t *s_week_days_lab[7];
static lv_obj_t *s_week_avg;
static lv_obj_t *s_week_best;
static lv_obj_t *s_week_best_sub;

/* Voyage plan (settings) widgets */
static lv_obj_t *s_routine_val;   /* one-cycle total "2h 10m" */
static lv_obj_t *s_plan_sails[4];
static lv_obj_t *s_plan_sail_labs[4];
static lv_obj_t *s_dur_btns[3];
static lv_obj_t *s_goal_val;
static lv_obj_t *s_goal_sub;
static lv_obj_t *s_break_sw;
static lv_obj_t *s_break_knob;

static void poll_focus(void);
static void switch_tab(uint8_t tab);
static void reset_idle(void);

static lv_obj_t *box(lv_obj_t *parent)
{
    lv_obj_t *o = lv_obj_create(parent);

    ui_strip(o);
    return o;
}

static lv_obj_t *fill_box(lv_obj_t *parent, int32_t w, int32_t h, uint32_t col)
{
    lv_obj_t *o = box(parent);

    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, ui_col(col), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    return o;
}

static lv_obj_t *dashed_hline(lv_obj_t *parent, int32_t w, uint32_t col, lv_opa_t opa)
{
    static const lv_point_precise_t pts[2] = { { 0, 1 }, { 460, 1 } };
    lv_obj_t *line = lv_line_create(parent);

    lv_line_set_points(line, pts, 2);
    lv_obj_set_size(line, w, 3);
    lv_obj_set_style_line_width(line, 2, 0);
    lv_obj_set_style_line_color(line, ui_col(col), 0);
    lv_obj_set_style_line_opa(line, opa, 0);
    lv_obj_set_style_line_dash_width(line, 5, 0);
    lv_obj_set_style_line_dash_gap(line, 4, 0);
    return line;
}

static void fmt_hm(char *buf, size_t n, unsigned minutes)
{
    snprintf(buf, n, "%uh %02um", minutes / 60u, minutes % 60u);
}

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

static void destroy_full_overlay(bool from_its_event);

static void reset_idle(void)
{
    s_last_touch_ticks = lv_tick_get();
    if (s_full_mode) {
        s_full_mode = false;
        destroy_full_overlay(true);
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

/* Voyage screens share the parchment backdrop and hide the status bar (figma has none). */
static void voyage_root(lv_obj_t *root)
{
    /* The screen-in animation fades the content from transparent; without this the dark
       app background shows through as a black flash before the parchment arrives. */
    lv_obj_set_style_bg_color(lv_screen_active(), ui_col(COL_V_PAPER), 0);
    ui_chrome_set_idle(true);
    lv_obj_set_style_pad_top(root, 14, 0);
    lv_obj_set_style_pad_bottom(root, 12, 0);
    lv_obj_set_style_pad_hor(root, 22, 0);
    ui_voyage_backdrop(root);
}

static void voyage_root_exit(void)
{
    lv_obj_t *root = ui_content();

    if (root != NULL) {
        lv_obj_set_style_bg_opa(root, LV_OPA_TRANSP, 0);
        ui_voyage_backdrop_remove(root);
    }
    ui_chrome_set_idle(false);
}

/* Islands used on the Voyage strip, the Logbook course and the plan strip. With tufts the
   island sits in a taller wrapper so the palm tufts above it are inside its parent's area
   (drawing outside a parent gets clipped). Returns the island body for styling. */
/* Two palm tufts above an island, drawn by the holder (no extra objects). */
static void isle_tufts_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target_obj(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_rect_dsc_t d;
    lv_area_t a;
    lv_area_t t;
    int32_t cx;

    lv_obj_get_coords(obj, &a);
    cx = (a.x1 + a.x2) / 2;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = ui_col(COL_V_GREEN_DK);
    d.radius = 1;
    t.x1 = cx - 2;
    t.x2 = cx - 1;
    t.y1 = a.y1;
    t.y2 = a.y1 + 6;
    lv_draw_rect(layer, &d, &t);
    t.x1 = cx + 1;
    t.x2 = cx + 2;
    t.y1 = a.y1 + 1;
    lv_draw_rect(layer, &d, &t);
}

/* Islands used on the Voyage strip, the Logbook course and the plan strip. With tufts the
   island sits in a taller holder so the tufts above it are inside its parent's area
   (drawing outside a parent gets clipped). Returns the island body for styling. */
static lv_obj_t *make_isle(lv_obj_t *parent, int32_t w, int32_t h, bool tufts)
{
    lv_obj_t *holder = parent;
    lv_obj_t *isle;

    if (tufts) {
        holder = box(parent);
        lv_obj_set_size(holder, w + 6, h + 12);
        lv_obj_add_event_cb(holder, isle_tufts_cb, LV_EVENT_DRAW_MAIN, NULL);
    }
    isle = box(holder);
    lv_obj_set_size(isle, w, h);
    lv_obj_set_style_radius(isle, h / 2, 0);
    lv_obj_set_style_border_width(isle, 2, 0);
    lv_obj_set_flex_flow(isle, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(isle, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    if (tufts) {
        lv_obj_align(isle, LV_ALIGN_BOTTOM_MID, 0, -3);
    }
    return isle;
}

static void style_isle(lv_obj_t *isle, bool reached, bool current)
{
    lv_obj_set_style_bg_color(isle, ui_col(reached ? COL_V_GREEN : 0xE7D6AD), 0);
    lv_obj_set_style_bg_opa(isle, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(isle, ui_col(current ? COL_V_CORAL : (reached ? COL_V_GREEN_DK : COL_V_ROPE)), 0);
    lv_obj_set_style_outline_width(isle, current ? 3 : 0, 0);
    lv_obj_set_style_outline_color(isle, ui_col(COL_V_CORAL), 0);
    lv_obj_set_style_outline_opa(isle, (lv_opa_t)64, 0);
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

    lv_obj_set_style_text_color(lab, ui_col(active ? COL_V_RUST : COL_V_MUTED), 0);
    lv_obj_set_style_bg_color(line, ui_col(COL_V_CORAL), 0);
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
    lv_obj_t *line;

    ui_strip(btn);
    ui_clickable(btn);
    lv_obj_set_size(btn, 78, 32);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    (void)ui_label(btn, name, &ui_font_fredoka_13, COL_V_MUTED);

    line = box(btn);
    lv_obj_set_size(line, 44, 3);
    lv_obj_set_style_radius(line, 2, 0);
    lv_obj_set_style_margin_top(line, 3, 0);

    s_tab_btns[idx] = btn;
    s_tab_lines[idx] = line;
    lv_obj_add_event_cb(btn, on_tab_click, LV_EVENT_SHORT_CLICKED, (void *)(uintptr_t)idx);
    return btn;
}

static lv_obj_t *build_tab_bar(lv_obj_t *root)
{
    lv_obj_t *bar = box(root);

    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_height(bar, 34);
    lv_obj_set_style_margin_bottom(bar, 6, 0);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(bar, 18, 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_color(bar, ui_col(0x164653), 0);
    lv_obj_set_style_border_opa(bar, (lv_opa_t)43, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);

    make_tab_btn(bar, "Voyage", TAB_TIMER);
    make_tab_btn(bar, "Logbook", TAB_TODAY);
    make_tab_btn(bar, "Chart", TAB_WEEK);
    return bar;
}

/* --------------------------------------------------------------------------
 * Tab 1: Voyage (compass-route timer)
 * -------------------------------------------------------------------------- */

static void place_dial_ship(float sailed)
{
    float a = sailed * 2.0f * 3.14159265f - 3.14159265f / 2.0f;
    int32_t x = (int32_t)lroundf(DIAL_SIZE / 2.0f + cosf(a) * DIAL_R) - 17;
    int32_t y = (int32_t)lroundf(DIAL_SIZE / 2.0f + sinf(a) * DIAL_R) - 20;

    if (s_ship != NULL) {
        lv_obj_set_pos(s_ship, x, y);
    }
}

static void dial_dots_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target_obj(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_rect_dsc_t d;
    lv_area_t a;
    float cx;
    float cy;
    int i;

    lv_obj_get_coords(obj, &a);
    cx = (a.x1 + a.x2) / 2.0f;
    cy = (a.y1 + a.y2) / 2.0f;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = ui_col(COL_V_NAVY);
    d.bg_opa = (lv_opa_t)140;
    d.radius = 2;
    for (i = 0; i < 52; i++) {
        float ang = (float)i * 2.0f * 3.14159265f / 52.0f;
        lv_area_t dot;
        dot.x1 = (int32_t)lroundf(cx + cosf(ang) * DIAL_R) - 1;
        dot.y1 = (int32_t)lroundf(cy + sinf(ang) * DIAL_R) - 1;
        dot.x2 = dot.x1 + 2;
        dot.y2 = dot.y1 + 2;
        lv_draw_rect(layer, &d, &dot);
    }
}

static void build_dial_ring(lv_obj_t *dial)
{
    lv_obj_t *sea = lv_arc_create(dial);
    int i;
    static const char *const dirs[4] = { "N", "E", "S", "W" };

    lv_obj_remove_style_all(sea);
    lv_obj_set_size(sea, DIAL_R * 2 + 16, DIAL_R * 2 + 16);
    lv_obj_center(sea);
    lv_arc_set_bg_angles(sea, 0, 360);
    lv_obj_remove_style(sea, NULL, LV_PART_KNOB);
    lv_obj_set_style_arc_width(sea, 16, LV_PART_MAIN);
    lv_obj_set_style_arc_color(sea, ui_col(0x9FC6C6), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(sea, (lv_opa_t)140, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(sea, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_clickable(sea, false);

    /* dashed route ahead: navy dots every 11px of the ring, drawn on top of the sea band */
    lv_obj_add_event_cb(sea, dial_dots_cb, LV_EVENT_DRAW_POST, NULL);

    s_arc = lv_arc_create(dial);
    lv_obj_remove_style_all(s_arc);
    lv_obj_set_size(s_arc, DIAL_R * 2 + 4, DIAL_R * 2 + 4);
    lv_obj_center(s_arc);
    lv_arc_set_rotation(s_arc, 270);
    lv_arc_set_bg_angles(s_arc, 0, 360);
    lv_arc_set_range(s_arc, 0, 360);
    lv_arc_set_value(s_arc, 0);
    lv_obj_remove_style(s_arc, NULL, LV_PART_KNOB);
    lv_obj_set_clickable(s_arc, false);
    lv_obj_set_style_arc_opa(s_arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_arc, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(s_arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_arc, ui_col(COL_V_CORAL), LV_PART_INDICATOR);

    for (i = 0; i < 4; i++) {
        float a = (float)i * 3.14159265f / 2.0f - 3.14159265f / 2.0f;
        lv_obj_t *lab = ui_label(dial, dirs[i], &ui_font_fredoka_11, COL_V_RUST);
        /* centre each letter on the ring (figma text-anchor middle); a fixed offset put the
           wider "W" under the face's edge */
        lv_obj_align(lab, LV_ALIGN_CENTER, (int32_t)lroundf(cosf(a) * 74), (int32_t)lroundf(sinf(a) * 74));
    }

    /* home port marker at the top of the route */
    {
        lv_obj_t *port = fill_box(dial, 14, 14, COL_V_PARCH);
        lv_obj_t *mark;
        lv_obj_set_style_radius(port, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(port, 2, 0);
        lv_obj_set_style_border_color(port, ui_col(COL_V_NAVY), 0);
        lv_obj_set_pos(port, DIAL_SIZE / 2 - 7, 15 - 7);
        mark = fill_box(port, 6, 2, COL_V_NAVY);
        lv_obj_align(mark, LV_ALIGN_CENTER, 0, 1);
        mark = fill_box(port, 2, 6, COL_V_NAVY);
        lv_obj_align(mark, LV_ALIGN_CENTER, 0, -1);
    }
}

static void build_dial_face(lv_obj_t *dial)
{
    lv_obj_t *face = box(dial);
    lv_obj_t *clock;

    lv_obj_set_size(face, DIAL_SIZE - 80, DIAL_SIZE - 80);
    lv_obj_center(face);
    lv_obj_set_style_radius(face, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(face, ui_col(0xFFFBEC), 0);
    lv_obj_set_style_bg_grad_color(face, ui_col(0xEFE0BB), 0);
    lv_obj_set_style_bg_grad_dir(face, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(face, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(face, 3, 0);
    lv_obj_set_style_border_color(face, ui_col(COL_V_ROPE), 0);
    lv_obj_set_style_shadow_width(face, 1, 0);
    lv_obj_set_style_shadow_offset_y(face, 2, 0);
    lv_obj_set_style_shadow_color(face, ui_col(COL_V_ROPE_DK), 0);
    lv_obj_set_style_shadow_opa(face, LV_OPA_COVER, 0);
    lv_obj_set_flex_flow(face, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(face, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(face, 3, 0);

    s_status = ui_label(face, "Ready to sail", &ui_font_fredoka_11, COL_V_RUST);

    clock = box(face);
    lv_obj_set_size(clock, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(clock, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(clock, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(clock, 1, 0);
    s_min = ui_label(clock, "25", &ui_font_fredoka_40, COL_V_DEEP);
    (void)ui_label(clock, ":", &ui_font_fredoka_40, COL_V_CORAL);
    s_sec = ui_label(clock, "00", &ui_font_fredoka_40, COL_V_DEEP);

    s_session_sub = ui_voyage_caps(face, "LEG 1 OF 4", COL_V_MUTED);
}

static void build_voyage_islands(lv_obj_t *view)
{
    lv_obj_t *row = box(view);
    lv_obj_t *line;
    lv_obj_t *tag;
    int i;

    lv_obj_set_size(row, LV_SIZE_CONTENT, 30);
    lv_obj_set_style_margin_top(row, 8, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 16, 0);

    line = dashed_hline(row, 150, COL_V_NAVY, (lv_opa_t)115);
    lv_obj_set_floating(line, true);
    lv_obj_align(line, LV_ALIGN_LEFT_MID, 10, 4);

    for (i = 0; i < 4; i++) {
        s_isles[i] = make_isle(row, 22, 14, true);
        style_isle(s_isles[i], false, i == 0);
    }
    tag = box(row);
    lv_obj_set_size(tag, LV_SIZE_CONTENT, 20);
    lv_obj_set_style_pad_hor(tag, 6, 0);
    lv_obj_set_style_bg_color(tag, ui_col(COL_V_NAVY), 0);
    lv_obj_set_style_bg_opa(tag, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(tag, 2, 0);
    lv_obj_set_style_border_color(tag, ui_col(COL_V_BRASS), 0);
    lv_obj_set_style_radius(tag, 6, 0);
    lv_obj_set_style_margin_left(tag, -4, 0);
    lv_obj_set_style_translate_y(tag, 4, 0);
    {
        lv_obj_t *lab = ui_label(tag, "Harbour", &ui_font_fredoka_11, COL_V_BRASS_HI);
        lv_obj_center(lab);
    }
}

static void build_timer_tab(lv_obj_t *parent)
{
    lv_obj_t *view;
    lv_obj_t *dial;
    lv_obj_t *actions;
    lv_obj_t *start;

    view = box(parent);
    lv_obj_set_size(view, lv_pct(100), lv_pct(100));
    lv_obj_align(view, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_pad_top(view, 6, 0);
    lv_obj_set_flex_flow(view, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(view, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_overflow_visible(view, true);

    dial = box(view);
    s_dial = dial;
    lv_obj_set_size(dial, DIAL_SIZE, DIAL_SIZE);
    lv_obj_set_style_radius(dial, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dial, ui_col(0xCFE3DC), 0);
    lv_obj_set_style_bg_opa(dial, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(dial, 4, 0);
    lv_obj_set_style_border_color(dial, ui_col(COL_V_BRASS), 0);
    lv_obj_set_style_outline_width(dial, 2, 0);
    lv_obj_set_style_outline_color(dial, ui_col(COL_V_NAVY), 0);
    lv_obj_set_style_shadow_width(dial, 1, 0);
    lv_obj_set_style_shadow_offset_y(dial, 7, 0);
    lv_obj_set_style_shadow_color(dial, ui_col(COL_V_ROPE_DK), 0);
    lv_obj_set_style_shadow_opa(dial, LV_OPA_COVER, 0);
    lv_obj_set_overflow_visible(dial, true);
    build_dial_ring(dial);
    build_dial_face(dial);
    s_ship = lv_image_create(dial);
    lv_image_set_src(s_ship, &ui_focus_sloop_34);
    lv_obj_set_floating(s_ship, true);
    place_dial_ship(0.0f);

    build_voyage_islands(view);

    actions = box(view);
    lv_obj_set_width(actions, lv_pct(100));
    lv_obj_set_height(actions, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(actions, 12, 0);
    lv_obj_set_style_pad_bottom(actions, 6, 0); /* room for the 3px drop edge */
    lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(actions, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    /* fixed width that fits the longest label so the icon + label stay centred */
    start = lv_button_create(actions);
    ui_strip(start);
    ui_clickable(start);
    ui_style_coral_button(start);
    lv_obj_set_size(start, 184, 48);
    lv_obj_set_flex_flow(start, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(start, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(start, 8, 0);
    s_start_ico = ui_icon(start, &ui_focus_ico_sail, 22, COL_V_CREAM);
    s_start_lab = ui_label(start, "Set sail", &ui_font_fredoka_16, COL_V_CREAM);
    lv_obj_add_event_cb(start, on_toggle_run, LV_EVENT_SHORT_CLICKED, NULL);

    s_tab_views[TAB_TIMER] = view;
}

/* --------------------------------------------------------------------------
 * Full-screen chart timer
 * -------------------------------------------------------------------------- */

static void chart_point(uint8_t leg, float t, float *x, float *y)
{
    const int16_t *a = ui_focus_chart_stop_xy[leg];
    const int16_t *c = ui_focus_chart_ctrl_xy[leg];
    const int16_t *b = ui_focus_chart_stop_xy[leg + 1];
    float u = 1.0f - t;

    *x = u * u * a[0] + 2.0f * u * t * c[0] + t * t * b[0];
    *y = u * u * a[1] + 2.0f * u * t * c[1] + t * t * b[1];
}

/* The sailed part of the route is a red dashed line (10 on, 6 off). The dash geometry is
   computed once into static arrays and drawn by one object's draw event, so the route costs
   no LVGL objects (internal RAM is shared with Wi-Fi/TLS on the ESP32). */
static void compute_chart_dashes(void)
{
    uint8_t leg;

    if (s_full_dash_count != 0) {
        return;
    }
    for (leg = 0; leg < UI_FOCUS_CHART_STOPS - 1; leg++) {
        float px;
        float py;
        float run = 0.0f;
        bool on = true;
        float seg_start_t = 0.0f;
        float sx;
        float sy;
        int k;

        chart_point(leg, 0.0f, &px, &py);
        sx = px;
        sy = py;
        for (k = 1; k <= 200; k++) {
            float t = (float)k / 200.0f;
            float x;
            float y;
            chart_point(leg, t, &x, &y);
            run += sqrtf((x - px) * (x - px) + (y - py) * (y - py));
            px = x;
            py = y;
            if ((on && run >= 10.0f) || (!on && run >= 6.0f) || k == 200) {
                if (on && s_full_dash_count < CHART_DASHES_MAX) {
                    uint8_t n = s_full_dash_count++;
                    s_full_dash_pts[n][0].x = (lv_value_precise_t)sx;
                    s_full_dash_pts[n][0].y = (lv_value_precise_t)sy;
                    s_full_dash_pts[n][1].x = (lv_value_precise_t)x;
                    s_full_dash_pts[n][1].y = (lv_value_precise_t)y;
                    s_full_dash_leg[n] = leg;
                    s_full_dash_t[n] = seg_start_t;
                }
                on = !on;
                run = 0.0f;
                sx = x;
                sy = y;
                seg_start_t = t;
            }
        }
    }
}

static void chart_route_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target_obj(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_line_dsc_t d;
    lv_area_t a;
    uint8_t i;

    lv_obj_get_coords(obj, &a);
    lv_draw_line_dsc_init(&d);
    d.width = 4;
    d.round_start = 1;
    d.round_end = 1;
    d.color = ui_col(0xC8442F);
    for (i = 0; i < s_full_dash_count; i++) {
        bool show = s_full_dash_leg[i] < s_full_leg ||
                    (s_full_dash_leg[i] == s_full_leg && s_full_sailed > 0.0f && s_full_dash_t[i] < s_full_sailed);
        if (!show) continue;
        d.p1.x = a.x1 + s_full_dash_pts[i][0].x;
        d.p1.y = a.y1 + s_full_dash_pts[i][0].y;
        d.p2.x = a.x1 + s_full_dash_pts[i][1].x;
        d.p2.y = a.y1 + s_full_dash_pts[i][1].y;
        lv_draw_line(layer, &d);
    }
}

static void build_full_overlay(void)
{
    lv_obj_t *o;
    lv_obj_t *bg;
    lv_obj_t *row;
    lv_obj_t *tag;
    uint8_t i;
    static const int16_t rot[4] = { -60, 40, -40, 60 };
    static const int8_t dy[4] = { 3, -3, 2, -3 };

    ui_swipe_enable(false); /* the full-screen chart has no swipe back (figma) */
    o = lv_obj_create(lv_screen_active());
    ui_strip(o);
    lv_obj_set_clickable(o, true);
    lv_obj_set_size(o, 480, 480);
    lv_obj_align(o, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(o, ui_col(0xEFD9A6), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(o, on_touch_focus, LV_EVENT_SHORT_CLICKED, NULL);

    bg = lv_image_create(o);
    lv_image_set_src(bg, &ui_focus_chart_bg);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_clickable(bg, false);

    compute_chart_dashes();
    s_full_route = box(o);
    lv_obj_set_size(s_full_route, 480, 480);
    lv_obj_set_pos(s_full_route, 0, 0);
    lv_obj_add_event_cb(s_full_route, chart_route_cb, LV_EVENT_DRAW_MAIN, NULL);

    for (i = 0; i < UI_FOCUS_CHART_STOPS; i++) {
        lv_obj_t *dot = fill_box(o, 12, 12, COL_V_CREAM);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(dot, 2, 0);
        lv_obj_set_style_border_color(dot, ui_col(0x6B4426), 0);
        lv_obj_set_pos(dot, ui_focus_chart_stop_xy[i][0] - 6, ui_focus_chart_stop_xy[i][1] - 6);
        s_full_stops[i] = dot;
    }

    s_full_ship = lv_image_create(o);
    lv_image_set_src(s_full_ship, &ui_focus_caravel);
    lv_obj_set_clickable(s_full_ship, false);

    /* timer digits sit on the scroll baked into the background (x 100..391, y 21..123) */
    row = box(o);
    lv_obj_set_size(row, 291, 102);
    lv_obj_set_pos(row, 100, 21);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, -2, 0);
    lv_obj_set_overflow_visible(row, true);
    for (i = 0; i < 4; i++) {
        lv_obj_t *d = lv_image_create(row);
        lv_image_set_src(d, ui_focus_digits[i == 0 ? 2 : i == 1 ? 5 : 0]);
        lv_image_set_pivot(d, 32, 52);
        lv_image_set_rotation(d, rot[i]);
        lv_obj_set_style_translate_y(d, dy[i], 0);
        s_full_digits[i] = d;
        if (i == 1) {
            lv_obj_t *colon = box(row);
            lv_obj_t *dot;
            lv_obj_set_size(colon, 20, 64);
            lv_obj_set_style_margin_hor(colon, 2, 0);
            lv_obj_set_flex_flow(colon, LV_FLEX_FLOW_COLUMN);
            lv_obj_set_flex_align(colon, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            lv_obj_set_style_pad_row(colon, 12, 0);
            lv_obj_set_style_translate_y(colon, -6, 0);
            for (int k = 0; k < 2; k++) {
                dot = fill_box(colon, 14, 14, 0xE2574A);
                lv_obj_set_style_radius(dot, 3, 0);
                lv_obj_set_style_border_width(dot, 3, 0);
                lv_obj_set_style_border_color(dot, ui_col(0x2B1608), 0);
            }
            s_full_colon = colon;
        }
    }

    tag = box(o);
    lv_obj_set_size(tag, LV_SIZE_CONTENT, 26);
    lv_obj_set_style_pad_hor(tag, 12, 0);
    lv_obj_set_style_bg_color(tag, ui_col(0xC8442F), 0);
    lv_obj_set_style_bg_opa(tag, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(tag, 2, 0);
    lv_obj_set_style_border_color(tag, ui_col(0x4A2A14), 0);
    lv_obj_set_style_radius(tag, 99, 0);
    lv_obj_set_style_shadow_width(tag, 1, 0);
    lv_obj_set_style_shadow_offset_x(tag, 3, 0);
    lv_obj_set_style_shadow_offset_y(tag, 3, 0);
    lv_obj_set_style_shadow_color(tag, ui_col(0x4A2A14), 0);
    lv_obj_set_style_shadow_opa(tag, (lv_opa_t)140, 0);
    lv_obj_set_style_transform_rotation(tag, -15, 0);
    lv_obj_align(tag, LV_ALIGN_TOP_MID, 0, 138);
    s_full_meta = ui_label(tag, "Leg 1 of 4 - bound for Lantern Isle", &ui_font_fredoka_13, COL_V_CREAM);
    lv_obj_center(s_full_meta);
    lv_obj_set_style_transform_pivot_x(tag, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(tag, LV_PCT(50), 0);

    s_full_overlay = o;
}

/* The overlay only exists while the full-screen chart is showing. */
static void destroy_full_overlay(bool from_its_event)
{
    uint8_t i;

    if (s_full_overlay == NULL) {
        return;
    }
    ui_swipe_enable(true);
    if (from_its_event) {
        lv_obj_delete_async(s_full_overlay);
    } else {
        lv_obj_delete(s_full_overlay);
    }
    s_full_overlay = NULL;
    s_full_route = NULL;
    s_full_colon = NULL;
    s_full_meta = NULL;
    s_full_ship = NULL;
    for (i = 0; i < 4; i++) s_full_digits[i] = NULL;
    for (i = 0; i < UI_FOCUS_CHART_STOPS; i++) s_full_stops[i] = NULL;
}

static void paint_full_overlay(const deck_focus_attr_t *f)
{
    float sailed = 0.0f;
    uint8_t leg = (uint8_t)(f->history.cycle_position % 4u);
    float x;
    float y;
    uint8_t i;
    char buf[64];
    unsigned m = f->timer.remain_s / 60u;
    unsigned s = f->timer.remain_s % 60u;
    uint8_t digit[4] = { (uint8_t)((m / 10u) % 10u), (uint8_t)(m % 10u), (uint8_t)(s / 10u), (uint8_t)(s % 10u) };

    if (f->timer.len_s > 0) {
        sailed = 1.0f - (float)f->timer.remain_s / (float)f->timer.len_s;
        if (sailed < 0.0f) sailed = 0.0f;
        if (sailed > 1.0f) sailed = 1.0f;
    }
    for (i = 0; i < 4; i++) {
        lv_image_set_src(s_full_digits[i], ui_focus_digits[digit[i]]);
    }
    lv_obj_set_style_opa(s_full_colon, (s % 2u) == 0u ? LV_OPA_COVER : (lv_opa_t)90, 0);

    s_full_leg = leg;
    s_full_sailed = sailed;
    lv_obj_invalidate(s_full_route);
    for (i = 0; i < UI_FOCUS_CHART_STOPS; i++) {
        bool reached = i <= leg;
        bool next = i == leg + 1;
        lv_obj_set_style_bg_color(s_full_stops[i], ui_col(reached ? 0xC8442F : next ? 0xFFD84A : COL_V_CREAM), 0);
        lv_obj_set_style_border_color(s_full_stops[i], ui_col(reached ? 0x6B2A1A : 0x6B4426), 0);
    }
    chart_point(leg, sailed, &x, &y);
    lv_obj_set_pos(s_full_ship, (int32_t)lroundf(x) - 40, (int32_t)lroundf(y) - 56);

    snprintf(buf, sizeof(buf), "Leg %u of 4 - bound for %s", (unsigned)leg + 1u, ui_focus_chart_stop_name[leg + 1]);
    lv_label_set_text(s_full_meta, buf);
}

/* --------------------------------------------------------------------------
 * Tab 2: Logbook
 * -------------------------------------------------------------------------- */

/* Log-page rules drawn by the card itself (no objects): faint navy lines every `step` px
   and an optional red margin line. */
typedef struct {
    int16_t first;
    int16_t step;
    int16_t count;
    int16_t margin_x; /* < 0: none, else x from the card's left edge */
} ruled_cfg_t;

static void ruled_cb(lv_event_t *e)
{
    const ruled_cfg_t *cfg = lv_event_get_user_data(e);
    lv_obj_t *obj = lv_event_get_target_obj(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_line_dsc_t d;
    lv_area_t a;
    int16_t i;

    lv_obj_get_coords(obj, &a);
    lv_draw_line_dsc_init(&d);
    d.width = 1;
    d.color = ui_col(COL_V_NAVY);
    d.opa = (lv_opa_t)26;
    for (i = 0; i < cfg->count; i++) {
        int32_t y = a.y1 + 2 + cfg->first + i * cfg->step;
        if (y >= a.y2 - 2) break;
        d.p1.x = a.x1 + 2;
        d.p2.x = a.x2 - 2;
        d.p1.y = d.p2.y = y;
        lv_draw_line(layer, &d);
    }
    if (cfg->margin_x >= 0) {
        d.width = 2;
        d.color = ui_col(COL_V_CORAL);
        d.opa = (lv_opa_t)90;
        d.p1.x = d.p2.x = a.x1 + cfg->margin_x;
        d.p1.y = a.y1 + 6;
        d.p2.y = a.y2 - 6;
        lv_draw_line(layer, &d);
    }
}

static void add_ruled(lv_obj_t *card, const ruled_cfg_t *cfg)
{
    lv_obj_add_event_cb(card, ruled_cb, LV_EVENT_DRAW_MAIN, (void *)cfg);
}

static void build_logbook_hero(lv_obj_t *view)
{
    lv_obj_t *hero = box(view);
    lv_obj_t *left;
    lv_obj_t *row;
    lv_obj_t *chest;

    ui_style_plank(hero);
    lv_obj_set_width(hero, lv_pct(100));
    lv_obj_set_height(hero, 96);
    lv_obj_set_style_pad_left(hero, 16, 0);
    lv_obj_set_style_pad_right(hero, 10, 0);
    lv_obj_set_flex_flow(hero, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hero, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    {
        static const ruled_cfg_t cfg = { 16, 18, 5, 7 };
        add_ruled(hero, &cfg);
    }

    left = box(hero);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(left, 2, 0);
    (void)ui_voyage_caps(left, "SAILED TODAY", COL_V_RUST);

    row = box(left);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(row, 6, 0);
    s_today_time = ui_label(row, "0h", &ui_font_fredoka_38, COL_V_DEEP);
    s_today_mins = ui_label(row, "00m", &ui_font_fredoka_26, COL_V_NAVY);
    lv_obj_set_style_translate_y(s_today_mins, -3, 0);

    s_today_sub = ui_label(left, "0 legs - 150 min to treasure", &ui_font_dm_bold_11, COL_V_MUTED);
    lv_obj_set_style_margin_top(s_today_sub, 5, 0);

    chest = box(hero);
    lv_obj_set_size(chest, 96, 88);
    lv_obj_set_flex_flow(chest, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(chest, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    s_today_chest = lv_image_create(chest);
    lv_image_set_src(s_today_chest, &ui_focus_chest);
    {
        lv_obj_t *pill = box(chest);
        lv_obj_set_size(pill, LV_SIZE_CONTENT, 18);
        lv_obj_set_style_pad_hor(pill, 8, 0);
        lv_obj_set_style_bg_color(pill, ui_col(COL_V_NAVY), 0);
        lv_obj_set_style_bg_opa(pill, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(pill, 2, 0);
        lv_obj_set_style_border_color(pill, ui_col(COL_V_BRASS), 0);
        lv_obj_set_style_radius(pill, 99, 0);
        lv_obj_set_style_margin_top(pill, -16, 0);
        s_today_goal_pct = ui_label(pill, "0%", &ui_font_fredoka_11, COL_V_BRASS_HI);
        lv_obj_center(s_today_goal_pct);
    }
}

static void build_logbook_course(lv_obj_t *view)
{
    lv_obj_t *course = box(view);
    lv_obj_t *port;
    lv_obj_t *route;
    lv_obj_t *line;
    lv_obj_t *goal;
    int i;

    lv_obj_set_width(course, lv_pct(100));
    lv_obj_set_height(course, 42);
    lv_obj_set_style_radius(course, 12, 0);
    lv_obj_set_style_bg_color(course, ui_col(COL_V_SEA_LT), 0);
    lv_obj_set_style_bg_grad_color(course, ui_col(0xC3DDD6), 0);
    lv_obj_set_style_bg_grad_dir(course, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(course, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(course, 2, 0);
    lv_obj_set_style_border_color(course, ui_col(COL_V_NAVY), 0);
    lv_obj_set_style_shadow_width(course, 1, 0);
    lv_obj_set_style_shadow_offset_y(course, 3, 0);
    lv_obj_set_style_shadow_color(course, ui_col(COL_V_ROPE_DK), 0);
    lv_obj_set_style_shadow_opa(course, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(course, 9, 0);
    lv_obj_set_flex_flow(course, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(course, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(course, 8, 0);

    port = box(course);
    lv_obj_set_size(port, LV_SIZE_CONTENT, 20);
    lv_obj_set_style_pad_hor(port, 6, 0);
    lv_obj_set_style_bg_color(port, ui_col(COL_V_NAVY), 0);
    lv_obj_set_style_bg_opa(port, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(port, 2, 0);
    lv_obj_set_style_border_color(port, ui_col(COL_V_BRASS), 0);
    lv_obj_set_style_radius(port, 6, 0);
    {
        lv_obj_t *lab = ui_label(port, "Port", &ui_font_fredoka_11, COL_V_BRASS_HI);
        lv_obj_center(lab);
    }

    route = box(course);
    lv_obj_set_flex_grow(route, 1);
    lv_obj_set_height(route, 30);
    lv_obj_set_flex_flow(route, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(route, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    line = dashed_hline(route, 300, COL_V_NAVY, (lv_opa_t)128);
    lv_obj_set_floating(line, true);
    lv_obj_set_width(line, lv_pct(100));
    lv_obj_align(line, LV_ALIGN_LEFT_MID, 0, 4);
    for (i = 0; i < COURSE_ISLANDS; i++) {
        s_course_isles[i] = make_isle(route, 22, 15, true);
        style_isle(s_course_isles[i], false, false);
        s_course_nums[i] = ui_label(s_course_isles[i], "", &ui_font_home_meta, 0x24451F);
    }

    goal = lv_image_create(course);
    lv_image_set_src(goal, &ui_focus_goal_badge);
}

static lv_obj_t *make_plaque(lv_obj_t *row, const char *caps, const char *val, const char *sub,
                             lv_obj_t **val_out, lv_obj_t **sub_out)
{
    lv_obj_t *p = box(row);
    lv_obj_t *line;

    ui_style_navy_plaque(p);
    lv_obj_set_flex_grow(p, 1);
    lv_obj_set_height(p, 50);
    lv_obj_set_style_pad_hor(p, 12, 0);
    lv_obj_set_style_pad_ver(p, 5, 0);
    lv_obj_set_flex_flow(p, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(p, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(p, 1, 0);
    {
        lv_obj_t *c = ui_label(p, caps, &ui_font_home_meta, COL_V_BRASS_HI);
        lv_obj_set_style_text_letter_space(c, 2, 0);
    }
    line = box(p);
    lv_obj_set_size(line, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(line, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(line, 9, 0);
    *val_out = ui_label(line, val, &ui_font_fredoka_24, 0xFFF4D4);
    *sub_out = ui_label(line, sub, &ui_font_dm_bold_11, 0xCFE5E2);
    return p;
}

static void add_recent_session_row(lv_obj_t *block, uint8_t index)
{
    lv_obj_t *row = box(block);
    lv_obj_t *medal;

    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, 30);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 6, 0);

    s_recent_times[index] = ui_label(row, "--:--", &ui_font_fredoka_13, COL_V_MUTED);
    lv_obj_set_width(s_recent_times[index], 42);

    medal = box(row);
    ui_style_brass_medal(medal);
    lv_obj_set_size(medal, 22, 22);
    {
        lv_obj_t *ico = ui_icon(medal, &ui_focus_ico_boat, 13, 0xF8E9C4);
        lv_obj_center(ico);
    }

    s_recent_durations[index] = ui_label(row, "Sailed 0 min", &ui_font_fredoka_13, COL_V_DEEP);
    lv_obj_set_flex_grow(s_recent_durations[index], 1);
    s_recent_legs[index] = ui_label(row, "Leg 1", &ui_font_fredoka_13, COL_V_MUTED);
    s_recent_rows[index] = row;
    lv_obj_set_hidden(row, true);
}

static void build_recent_sessions(lv_obj_t *view)
{
    lv_obj_t *page = box(view);
    lv_obj_t *head;

    ui_style_plank(page);
    lv_obj_set_style_bg_color(page, ui_col(0xFFFBEE), 0);
    lv_obj_set_style_bg_grad_color(page, ui_col(0xF1E3C2), 0);
    lv_obj_set_width(page, lv_pct(100));
    lv_obj_set_height(page, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_left(page, 22, 0);
    lv_obj_set_style_pad_right(page, 14, 0);
    lv_obj_set_style_pad_top(page, 6, 0);
    lv_obj_set_style_pad_bottom(page, 4, 0);
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
    {
        static const ruled_cfg_t cfg = { 27, 30, 3, 12 };
        add_ruled(page, &cfg);
    }

    head = box(page);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_set_height(head, 22);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    (void)ui_voyage_caps(head, "SHIP'S LOG", COL_V_RUST);
    s_recent_goal = ui_label(head, "Goal 150 min", &ui_font_fredoka_11, COL_V_NAVY);

    add_recent_session_row(page, 0);
    add_recent_session_row(page, 1);
    add_recent_session_row(page, 2);
}

static void build_today_tab(lv_obj_t *parent)
{
    lv_obj_t *view = box(parent);
    lv_obj_t *m_row;

    lv_obj_set_size(view, lv_pct(100), lv_pct(100));
    lv_obj_align(view, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_flex_flow(view, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(view, 7, 0);
    lv_obj_set_style_pad_bottom(view, 4, 0);
    enable_vertical_scroll(view);
    lv_obj_set_hidden(view, true);

    build_logbook_hero(view);
    build_logbook_course(view);

    m_row = box(view);
    lv_obj_set_width(m_row, lv_pct(100));
    lv_obj_set_height(m_row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(m_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(m_row, 8, 0);
    lv_obj_set_style_pad_bottom(m_row, 3, 0);
    {
        lv_obj_t *sub;
        (void)make_plaque(m_row, "DAYS AT SEA", "0", "in a row", &s_today_streak, &sub);
    }
    (void)make_plaque(m_row, "LONGEST VOYAGE", "0", "min - none yet", &s_today_best, &s_today_best_sub);

    build_recent_sessions(view);
    s_tab_views[TAB_TODAY] = view;
}

/* --------------------------------------------------------------------------
 * Tab 3: Chart (week)
 * -------------------------------------------------------------------------- */

static uint16_t s_week_minutes[7];
static const char * const s_week_days[7] = { "M", "T", "W", "T", "F", "S", "S" };

static void build_week_summary(lv_obj_t *view)
{
    lv_obj_t *card = box(view);
    lv_obj_t *left;
    lv_obj_t *pill;

    ui_style_plank(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 74);
    lv_obj_set_style_pad_left(card, 16, 0);
    lv_obj_set_style_pad_right(card, 14, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    left = box(card);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(left, 1, 0);
    (void)ui_voyage_caps(left, "THIS WEEK", COL_V_RUST);
    s_week_time = ui_label(left, "0h 00m", &ui_font_fredoka_34, COL_V_DEEP);
    s_week_legs = ui_label(left, "0 legs at sea", &ui_font_dm_bold_11, COL_V_MUTED);
    lv_obj_set_style_margin_top(s_week_legs, 3, 0);

    pill = box(card);
    lv_obj_set_size(pill, LV_SIZE_CONTENT, 24);
    lv_obj_set_style_pad_hor(pill, 9, 0);
    lv_obj_set_style_bg_color(pill, ui_col(0xD6ECC9), 0);
    lv_obj_set_style_bg_opa(pill, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(pill, 2, 0);
    lv_obj_set_style_border_color(pill, ui_col(0x6E9A5E), 0);
    lv_obj_set_style_radius(pill, 99, 0);
    {
        lv_obj_t *lab = ui_label(pill, "Current week", &ui_font_fredoka_11, 0x2F5A27);
        lv_obj_center(lab);
    }
}

static void build_week_chart(lv_obj_t *view)
{
    lv_obj_t *card = box(view);
    uint8_t i;

    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 140);
    lv_obj_set_style_radius(card, 12, 0);
    lv_obj_set_style_bg_color(card, ui_col(0xFBF3DC), 0);
    lv_obj_set_style_bg_grad_color(card, ui_col(0xEFE1BD), 0);
    lv_obj_set_style_bg_grad_dir(card, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(card, 2, 0);
    lv_obj_set_style_border_color(card, ui_col(COL_V_NAVY), 0);
    lv_obj_set_style_shadow_width(card, 1, 0);
    lv_obj_set_style_shadow_offset_y(card, 3, 0);
    lv_obj_set_style_shadow_color(card, ui_col(COL_V_ROPE_DK), 0);
    lv_obj_set_style_shadow_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(card, 10, 0);
    lv_obj_set_style_pad_top(card, 8, 0);
    lv_obj_set_style_pad_bottom(card, 6, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(card, 6, 0);
    {
        static const ruled_cfg_t cfg = { 4, 23, 6, -1 };
        add_ruled(card, &cfg);
    }

    for (i = 0; i < 7; i++) {
        lv_obj_t *col = box(card);
        lv_obj_t *track;
        lv_obj_t *bar;
        lv_obj_t *cap;

        lv_obj_set_flex_grow(col, 1);
        lv_obj_set_height(col, lv_pct(100));
        lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_row(col, 3, 0);

        s_week_nums[i] = ui_label(col, "", &ui_font_fredoka_11, COL_V_DEEP);
        lv_obj_set_height(s_week_nums[i], 13);

        track = box(col);
        lv_obj_set_width(track, lv_pct(100));
        lv_obj_set_flex_grow(track, 1);
        lv_obj_set_style_radius(track, 6, 0);
        lv_obj_set_style_bg_color(track, ui_col(COL_V_NAVY), 0);
        lv_obj_set_style_bg_opa(track, (lv_opa_t)15, 0);
        lv_obj_set_style_border_color(track, ui_col(COL_V_NAVY), 0);
        lv_obj_set_style_border_opa(track, (lv_opa_t)77, 0);
        lv_obj_set_style_clip_corner(track, true, 0);
        lv_obj_set_flex_flow(track, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(track, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        s_week_tracks[i] = track;

        bar = box(track);
        lv_obj_set_size(bar, lv_pct(100), 4);
        lv_obj_set_style_radius(bar, 6, 0);
        lv_obj_set_style_bg_color(bar, ui_col(0x3D93B5), 0);
        lv_obj_set_style_bg_grad_color(bar, ui_col(COL_V_NAVY), 0);
        lv_obj_set_style_bg_grad_dir(bar, LV_GRAD_DIR_VER, 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        lv_obj_set_overflow_visible(bar, true);
        cap = fill_box(bar, lv_pct(100), 6, 0x8CC8D8);
        lv_obj_set_style_radius(cap, 3, 0);
        lv_obj_align(cap, LV_ALIGN_TOP_MID, 0, -3);
        s_week_bars[i] = bar;

        s_week_days_lab[i] = ui_label(col, s_week_days[i], &ui_font_fredoka_11, COL_V_MUTED);
        lv_obj_set_style_pad_hor(s_week_days_lab[i], 7, 0);
        lv_obj_set_style_radius(s_week_days_lab[i], 99, 0);
    }
}

static void build_weekly_goal(lv_obj_t *view)
{
    lv_obj_t *card = box(view);
    lv_obj_t *head;
    lv_obj_t *route;
    lv_obj_t *line;
    lv_obj_t *goal;

    ui_style_plank(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_hor(card, 12, 0);
    lv_obj_set_style_pad_top(card, 6, 0);
    lv_obj_set_style_pad_bottom(card, 6, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);

    head = box(card);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_set_height(head, 18);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    (void)ui_voyage_caps(head, "WEEKLY CROSSING", COL_V_RUST);
    s_week_goal_lab = ui_label(head, "0h 00m / 10h", &ui_font_fredoka_11, COL_V_NAVY);

    route = box(card);
    lv_obj_set_width(route, lv_pct(100));
    lv_obj_set_height(route, 30);
    lv_obj_set_overflow_visible(route, true);
    line = dashed_hline(route, 300, COL_V_NAVY, (lv_opa_t)115);
    lv_obj_set_width(line, lv_pct(100));
    lv_obj_align(line, LV_ALIGN_LEFT_MID, 0, 0);
    s_week_goal_bar = fill_box(route, 0, 4, COL_V_CORAL);
    lv_obj_set_style_radius(s_week_goal_bar, 4, 0);
    lv_obj_align(s_week_goal_bar, LV_ALIGN_LEFT_MID, 0, 0);
    goal = lv_image_create(route);
    lv_image_set_src(goal, &ui_focus_goal_badge);
    lv_obj_align(goal, LV_ALIGN_RIGHT_MID, 0, 0);
    s_week_goal_ship = lv_image_create(route);
    lv_image_set_src(s_week_goal_ship, &ui_focus_sloop_30);
    lv_obj_align(s_week_goal_ship, LV_ALIGN_LEFT_MID, -4, -4);
}

static void build_week_tab(lv_obj_t *parent)
{
    lv_obj_t *view = box(parent);
    lv_obj_t *m_row;

    lv_obj_set_size(view, lv_pct(100), lv_pct(100));
    lv_obj_align(view, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_flex_flow(view, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(view, 7, 0);
    lv_obj_set_style_pad_bottom(view, 4, 0);
    enable_vertical_scroll(view);
    lv_obj_set_hidden(view, true);

    build_week_summary(view);
    build_week_chart(view);
    build_weekly_goal(view);

    m_row = box(view);
    lv_obj_set_width(m_row, lv_pct(100));
    lv_obj_set_height(m_row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(m_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(m_row, 8, 0);
    lv_obj_set_style_pad_bottom(m_row, 3, 0);
    {
        lv_obj_t *sub;
        (void)make_plaque(m_row, "DAILY AVERAGE", "0", "min a day", &s_week_avg, &sub);
    }
    (void)make_plaque(m_row, "BEST DAY", "0", "min - none yet", &s_week_best, &s_week_best_sub);

    s_tab_views[TAB_WEEK] = view;
}

/* --------------------------------------------------------------------------
 * Main Focus Entry / Poll / Exit
 * -------------------------------------------------------------------------- */

static void enter_focus(lv_obj_t *root)
{
    lv_obj_t *content;

    s_id_focus = deck_create(DECK_TYPE_FOCUS, "Focus");
    voyage_root(root);
    ui_title_bar_voyage(root, "CAPTAIN'S WATCH", "Focus", on_back_home, &ui_ico_settings, on_open_settings);

    build_tab_bar(root);

    content = box(root);
    lv_obj_set_width(content, lv_pct(100));
    lv_obj_set_flex_grow(content, 1);
    lv_obj_set_overflow_visible(content, true);

    build_timer_tab(content);
    build_today_tab(content);
    build_week_tab(content);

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

static void paint_course(uint16_t sessions)
{
    uint8_t i;
    char buf[8];

    for (i = 0; i < COURSE_ISLANDS; i++) {
        bool reached = i < sessions;
        style_isle(s_course_isles[i], reached, false);
        if (reached) {
            snprintf(buf, sizeof(buf), "%u", (unsigned)i + 1u);
            lv_label_set_text(s_course_nums[i], buf);
        } else {
            lv_label_set_text(s_course_nums[i], "");
        }
    }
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
    uint16_t week_sessions = 0;
    uint16_t max_day = 0;
    uint32_t expected_days[7];
    uint32_t today_key;
    uint8_t best_day = 0;
    uint8_t day_index = 255;
    uint8_t last_day;
    uint8_t streak = 0;
    uint16_t goal;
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
    goal = f->settings.daily_goal_min != 0 ? f->settings.daily_goal_min : 1;

    /* Logbook hero, chest and course */
    snprintf(buf, sizeof(buf), "%uh", s_tracked_minutes / 60u);
    lv_label_set_text(s_today_time, buf);
    snprintf(buf, sizeof(buf), "%02um", s_tracked_minutes % 60u);
    lv_label_set_text(s_today_mins, buf);
    if (s_tracked_minutes >= goal) {
        snprintf(buf, sizeof(buf), "%u legs - treasure found", s_completed_sessions);
    } else {
        snprintf(buf, sizeof(buf), "%u legs - %u min to treasure", s_completed_sessions,
                 (unsigned)(goal - s_tracked_minutes));
    }
    lv_label_set_text(s_today_sub, buf);
    snprintf(buf, sizeof(buf), "%u%%", (unsigned)(s_tracked_minutes * 100u / goal));
    lv_label_set_text(s_today_goal_pct, buf);
    lv_image_set_src(s_today_chest, s_tracked_minutes >= goal ? &ui_focus_chest_open : &ui_focus_chest);
    paint_course(s_completed_sessions);
    snprintf(buf, sizeof(buf), "Goal %u min", f->settings.daily_goal_min);
    lv_label_set_text(s_recent_goal, buf);

    /* Week, counted only up to today (later days have not happened yet). */
    last_day = day_index < 7 ? day_index : 6;
    for (i = 0; i < 7; i++) {
        bool valid = f->history.week_key == week && f->history.days[i].date_key == expected_days[i] && i <= last_day;
        uint16_t min = valid ? f->history.days[i].minutes : 0;
        s_week_minutes[i] = min;
        total += min;
        week_sessions += valid ? f->history.days[i].sessions : 0;
        if (min > max_day) { max_day = min; best_day = i; }
    }
    for (i = day_index + 1; i > 0; i--) {
        if (s_week_minutes[i - 1] == 0) {
            if (i == day_index + 1) continue;
            break;
        }
        streak++;
    }
    snprintf(buf, sizeof(buf), "%u", streak);
    lv_label_set_text(s_today_streak, buf);
    snprintf(buf, sizeof(buf), "%u", today != NULL ? today->best_minutes : 0);
    lv_label_set_text(s_today_best, buf);
    if (today != NULL && today->best_minutes != 0)
        snprintf(buf, sizeof(buf), "min - at %02u:%02u", today->best_hhmm / 100, today->best_hhmm % 100);
    else snprintf(buf, sizeof(buf), "min - none yet");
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
        snprintf(buf, sizeof(buf), "Sailed %u min", f->history.recent[i].minutes);
        lv_label_set_text(s_recent_durations[i], buf);
        if (s_completed_sessions > i) {
            snprintf(buf, sizeof(buf), "Leg %u", (unsigned)(s_completed_sessions - i));
        } else {
            snprintf(buf, sizeof(buf), "Leg -");
        }
        lv_label_set_text(s_recent_legs[i], buf);
    }

    fmt_hm(buf, sizeof(buf), total);
    lv_label_set_text(s_week_time, buf);
    snprintf(buf, sizeof(buf), "%u legs at sea", week_sessions);
    lv_label_set_text(s_week_legs, buf);
    {
        char t[16];
        fmt_hm(t, sizeof(t), total);
        snprintf(buf, sizeof(buf), "%s / %uh", t, WEEK_GOAL_MIN / 60u);
        lv_label_set_text(s_week_goal_lab, buf);
    }
    {
        lv_obj_t *route = lv_obj_get_parent(s_week_goal_bar);
        int32_t w;
        uint32_t part = total >= WEEK_GOAL_MIN ? 100u : total * 100u / WEEK_GOAL_MIN;
        lv_obj_update_layout(route);
        w = (lv_obj_get_content_width(route) - 34) * (int32_t)part / 100;
        lv_obj_set_width(s_week_goal_bar, w);
        lv_obj_align(s_week_goal_ship, LV_ALIGN_LEFT_MID, w - 14, -4);
    }
    snprintf(buf, sizeof(buf), "%u", (unsigned)(total / (unsigned)(last_day + 1u)));
    lv_label_set_text(s_week_avg, buf);
    snprintf(buf, sizeof(buf), "%u", max_day);
    lv_label_set_text(s_week_best, buf);
    if (max_day == 0) snprintf(buf, sizeof(buf), "min - none yet");
    else snprintf(buf, sizeof(buf), "min - %s", names[best_day]);
    lv_label_set_text(s_week_best_sub, buf);
    for (i = 0; i < 7; i++) {
        bool ahead = day_index < 7 && i > day_index;
        bool is_today = i == day_index;
        int32_t track_h;
        int32_t h;

        lv_obj_update_layout(s_week_tracks[i]);
        track_h = lv_obj_get_content_height(s_week_tracks[i]);
        h = (ahead || max_day == 0) ? 0 : (int32_t)(s_week_minutes[i] * (uint32_t)track_h / max_day);
        if (!ahead && h < 4) h = 4;
        lv_obj_set_height(s_week_bars[i], h);
        lv_obj_set_hidden(s_week_bars[i], ahead);
        lv_obj_set_style_bg_color(s_week_bars[i], ui_col(is_today ? 0xE9785C : 0x3D93B5), 0);
        lv_obj_set_style_bg_grad_color(s_week_bars[i], ui_col(is_today ? COL_V_CORAL_DK : COL_V_NAVY), 0);
        lv_obj_set_style_bg_color(lv_obj_get_child(s_week_bars[i], 0), ui_col(is_today ? 0xF6B59F : 0x8CC8D8), 0);
        lv_obj_set_style_border_width(s_week_tracks[i], ahead ? 1 : 0, 0);
        if (ahead) {
            lv_label_set_text(s_week_nums[i], "");
        } else {
            snprintf(buf, sizeof(buf), "%u", s_week_minutes[i]);
            lv_label_set_text(s_week_nums[i], buf);
        }
        lv_obj_set_style_bg_color(s_week_days_lab[i], ui_col(COL_V_CORAL), 0);
        lv_obj_set_style_bg_opa(s_week_days_lab[i], is_today ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(s_week_days_lab[i], ui_col(is_today ? COL_V_CREAM : COL_V_MUTED), 0);
    }
    s_painted_history = f->history;
    s_painted_goal = f->settings.daily_goal_min;
    s_stats_valid = true;
}

static void poll_focus(void)
{
    deck_obj_t fo;
    char buf[32];
    float sailed;
    const char *st;
    const char *go;
    const lv_image_dsc_t *ico;
    const deck_focus_attr_t *f;
    uint8_t leg;
    uint8_t i;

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
        destroy_full_overlay(false);
    }

    /* Check idle timeout for full mode (10s running in timer tab) */
    if (f->timer.run && f->timer.phase == DECK_FOCUS_WORK &&
        s_cur_tab == TAB_TIMER && !s_full_mode) {
        if (lv_tick_elaps(s_last_touch_ticks) > 10000) {
            s_full_mode = true;
            s_seq = 0;
            if (s_full_overlay == NULL) {
                build_full_overlay();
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

    if (s_full_mode) {
        if (s_full_overlay != NULL) {
            paint_full_overlay(f);
        }
        return;
    }

    snprintf(buf, sizeof(buf), "%02u", f->timer.remain_s / 60);
    lv_label_set_text(s_min, buf);
    snprintf(buf, sizeof(buf), "%02u", f->timer.remain_s % 60);
    lv_label_set_text(s_sec, buf);

    sailed = 0.0f;
    if (f->timer.len_s > 0 && f->timer.phase == DECK_FOCUS_WORK) {
        sailed = 1.0f - (float)f->timer.remain_s / (float)f->timer.len_s;
        if (sailed < 0.0f) sailed = 0.0f;
        if (sailed > 1.0f) sailed = 1.0f;
    }
    lv_arc_set_value(s_arc, (int32_t)lroundf(sailed * 360.0f));
    place_dial_ship(sailed);

    if (f->timer.phase != DECK_FOCUS_WORK) {
        st = f->timer.phase == DECK_FOCUS_LONG_BREAK ? "In harbour" : "Short rest";
        go = f->timer.run ? "Drop anchor" : "Weigh anchor";
        ico = f->timer.run ? &ui_focus_ico_anchor_down : &ui_focus_ico_anchor_up;
    } else if (f->timer.run) {
        st = "Under way";
        go = "Drop anchor";
        ico = &ui_focus_ico_anchor_down;
    } else if (f->timer.remain_s == 0) {
        st = "Landfall!";
        go = "Sail again";
        ico = &ui_focus_ico_again;
    } else if (f->timer.remain_s < f->timer.len_s) {
        st = "At anchor";
        go = "Weigh anchor";
        ico = &ui_focus_ico_anchor_up;
    } else {
        st = "Ready to sail";
        go = "Set sail";
        ico = &ui_focus_ico_sail;
    }
    lv_label_set_text(s_status, st);
    lv_label_set_text(s_start_lab, go);
    lv_image_set_src(s_start_ico, ico);

    leg = (uint8_t)(f->history.cycle_position % 4u);
    snprintf(buf, sizeof(buf), "LEG %u OF 4", (unsigned)leg + 1u);
    lv_label_set_text(s_session_sub, buf);
    for (i = 0; i < 4; i++) {
        style_isle(s_isles[i], i < leg, i == leg);
    }
}

static void exit_focus(void)
{
    uint8_t i;

    if (s_cur_tab == TAB_TIMER) {
        (void)deck_action(s_id_focus, DECK_ACT_PAUSE, NULL);
    }
    s_stats_valid = false;
    s_full_mode = false;
    destroy_full_overlay(false);
    voyage_root_exit();
    s_arc = NULL;
    s_dial = NULL;
    s_ship = NULL;
    s_status = NULL;
    s_min = NULL;
    s_sec = NULL;
    s_session_sub = NULL;
    s_start_ico = NULL;
    s_start_lab = NULL;
    for (i = 0; i < 4; i++) {
        s_isles[i] = NULL;
    }
    s_today_time = NULL;
    s_today_mins = NULL;
    s_today_sub = NULL;
    s_today_goal_pct = NULL;
    s_today_chest = NULL;
    for (i = 0; i < COURSE_ISLANDS; i++) {
        s_course_isles[i] = NULL;
        s_course_nums[i] = NULL;
    }
    s_today_streak = NULL;
    s_today_best = NULL;
    s_today_best_sub = NULL;
    s_recent_goal = NULL;
    for (i = 0; i < 3; i++) {
        s_recent_rows[i] = NULL;
        s_recent_times[i] = NULL;
        s_recent_durations[i] = NULL;
        s_recent_legs[i] = NULL;
    }
    s_week_time = NULL;
    s_week_legs = NULL;
    s_week_goal_lab = NULL;
    s_week_goal_bar = NULL;
    s_week_goal_ship = NULL;
    s_week_avg = NULL;
    s_week_best = NULL;
    s_week_best_sub = NULL;
    for (i = 0; i < 7; i++) {
        s_week_bars[i] = NULL;
        s_week_tracks[i] = NULL;
        s_week_nums[i] = NULL;
        s_week_days_lab[i] = NULL;
    }
    s_tab_btns[0] = s_tab_btns[1] = s_tab_btns[2] = NULL;
    s_tab_lines[0] = s_tab_lines[1] = s_tab_lines[2] = NULL;
    s_tab_views[0] = s_tab_views[1] = s_tab_views[2] = NULL;
}

/* --------------------------------------------------------------------------
 * Voyage plan (STATE_FOCUS_SETTINGS)
 * -------------------------------------------------------------------------- */

static void update_settings_labels(void)
{
    char buf[48];
    unsigned cycle = s_session_length * 4u + 5u * 3u + 15u;
    uint8_t i;

    if (s_routine_val != NULL) {
        snprintf(buf, sizeof(buf), "%uh %02um", cycle / 60u, cycle % 60u);
        lv_label_set_text(s_routine_val, buf);
    }
    for (i = 0; i < 4; i++) {
        if (s_plan_sails[i] != NULL) {
            lv_obj_set_flex_grow(s_plan_sails[i], (uint8_t)s_session_length);
            snprintf(buf, sizeof(buf), "%u", s_session_length);
            lv_label_set_text(s_plan_sail_labs[i], buf);
        }
    }
    if (s_goal_val != NULL) {
        snprintf(buf, sizeof(buf), "%u min", s_daily_goal);
        lv_label_set_text(s_goal_val, buf);
    }
    if (s_goal_sub != NULL) {
        snprintf(buf, sizeof(buf), "%uh %02um a day - about %u legs", s_daily_goal / 60u, s_daily_goal % 60u,
                 (unsigned)((s_daily_goal + s_session_length - 1u) / (s_session_length != 0 ? s_session_length : 1u)));
        lv_label_set_text(s_goal_sub, buf);
    }
}

static void style_dur_btn(lv_obj_t *btn, bool selected)
{
    uint32_t i;

    if (selected) {
        ui_style_coral_button(btn);
        lv_obj_set_style_radius(btn, 12, 0);
    } else {
        ui_style_parch_button(btn);
    }
    for (i = 0; i < lv_obj_get_child_count(btn); i++) {
        lv_obj_t *c = lv_obj_get_child(btn, (int32_t)i);
        uint32_t k;
        lv_obj_set_style_text_color(c, ui_col(selected ? COL_V_CREAM : COL_V_NAVY), 0);
        for (k = 0; k < lv_obj_get_child_count(c); k++) {
            lv_obj_set_style_text_color(lv_obj_get_child(c, (int32_t)k), ui_col(selected ? COL_V_CREAM : COL_V_NAVY), 0);
        }
    }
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
    ui_style_voyage_switch(s_break_sw, s_break_knob, s_auto_break);
}

static lv_obj_t *legend_item(lv_obj_t *row, const char *text, uint32_t fill, uint32_t edge, int32_t radius)
{
    lv_obj_t *it = box(row);
    lv_obj_t *sw;

    lv_obj_set_size(it, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(it, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(it, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(it, 5, 0);
    sw = fill_box(it, 14, 10, fill);
    lv_obj_set_style_radius(sw, radius, 0);
    lv_obj_set_style_border_width(sw, 1, 0);
    lv_obj_set_style_border_color(sw, ui_col(edge), 0);
    (void)ui_label(it, text, &ui_font_dm_bold_11, COL_V_MUTED);
    return it;
}

static void build_routine_hero(lv_obj_t *list)
{
    lv_obj_t *card = box(list);
    lv_obj_t *head;
    lv_obj_t *strip;
    lv_obj_t *legend;
    uint8_t i;

    ui_style_plank(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_hor(card, 12, 0);
    lv_obj_set_style_pad_top(card, 7, 0);
    lv_obj_set_style_pad_bottom(card, 9, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, 6, 0);

    head = box(card);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_set_height(head, 18);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    (void)ui_voyage_caps(head, "ONE CYCLE", COL_V_RUST);
    s_routine_val = ui_label(head, "2h 10m", &ui_font_fredoka_13, COL_V_NAVY);

    strip = box(card);
    lv_obj_set_width(strip, lv_pct(100));
    lv_obj_set_height(strip, 36);
    lv_obj_set_flex_flow(strip, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(strip, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(strip, 3, 0);
    for (i = 0; i < 4; i++) {
        lv_obj_t *sail = box(strip);
        lv_obj_t *img;
        lv_obj_set_height(sail, 30);
        lv_obj_set_width(sail, 1);
        lv_obj_set_flex_grow(sail, (uint8_t)s_session_length);
        lv_obj_set_style_radius(sail, 7, 0);
        lv_obj_set_style_bg_color(sail, ui_col(0x3D93B5), 0);
        lv_obj_set_style_bg_grad_color(sail, ui_col(COL_V_NAVY), 0);
        lv_obj_set_style_bg_grad_dir(sail, LV_GRAD_DIR_VER, 0);
        lv_obj_set_style_bg_opa(sail, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(sail, 2, 0);
        lv_obj_set_style_border_color(sail, ui_col(0x0F4A60), 0);
        lv_obj_set_flex_flow(sail, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(sail, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(sail, 2, 0);
        img = lv_image_create(sail);
        lv_image_set_src(img, &ui_focus_sloop_22);
        s_plan_sail_labs[i] = ui_label(sail, "25", &ui_font_fredoka_13, COL_V_CREAM);
        s_plan_sails[i] = sail;
        if (i < 3) {
            lv_obj_t *rest = make_isle(strip, 22, 24, false);
            lv_obj_set_width(rest, 1);
            lv_obj_set_flex_grow(rest, 9);
            lv_obj_set_style_min_width(rest, 22, 0);
            style_isle(rest, true, false);
            (void)ui_label(rest, "5", &ui_font_fredoka_11, 0x24451F);
        } else {
            lv_obj_t *harbour = box(strip);
            lv_obj_t *lab;
            lv_obj_set_height(harbour, 30);
            lv_obj_set_width(harbour, 1);
            lv_obj_set_flex_grow(harbour, 15);
            lv_obj_set_style_radius(harbour, 7, 0);
            lv_obj_set_style_bg_color(harbour, ui_col(COL_V_NAVY), 0);
            lv_obj_set_style_bg_opa(harbour, LV_OPA_COVER, 0);
            lv_obj_set_style_border_width(harbour, 2, 0);
            lv_obj_set_style_border_color(harbour, ui_col(COL_V_BRASS), 0);
            lab = ui_label(harbour, "15", &ui_font_fredoka_13, COL_V_BRASS_HI);
            lv_obj_center(lab);
        }
    }

    legend = box(card);
    lv_obj_set_width(legend, lv_pct(100));
    lv_obj_set_height(legend, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(legend, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(legend, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(legend, 12, 0);
    (void)legend_item(legend, "Focus", COL_V_NAVY, 0x0F4A60, 3);
    (void)legend_item(legend, "Short rest", COL_V_GREEN, COL_V_GREEN_DK, 5);
    (void)legend_item(legend, "Long break", COL_V_NAVY, COL_V_BRASS, 3);
    {
        lv_obj_t *sp = box(legend);
        lv_obj_set_flex_grow(sp, 1);
        lv_obj_set_height(sp, 1);
        (void)ui_label(legend, "minutes", &ui_font_dm_bold_11, COL_V_MUTED);
    }
}

static lv_obj_t *make_dur_btn(lv_obj_t *row, uint16_t min, const char *name)
{
    lv_obj_t *btn = lv_button_create(row);
    lv_obj_t *line;
    char buf[8];

    ui_strip(btn);
    ui_clickable(btn);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_height(btn, 50);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(btn, 1, 0);

    line = box(btn);
    lv_obj_set_size(line, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(line, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(line, 2, 0);
    snprintf(buf, sizeof(buf), "%u", min);
    (void)ui_label(line, buf, &ui_font_fredoka_22, COL_V_NAVY);
    (void)ui_label(line, "min", &ui_font_fredoka_11, COL_V_NAVY);
    {
        lv_obj_t *c = ui_voyage_caps(btn, name, COL_V_NAVY);
        lv_obj_set_style_opa(c, (lv_opa_t)204, 0);
    }

    style_dur_btn(btn, s_session_length == min);
    lv_obj_add_event_cb(btn, on_dur_select, LV_EVENT_SHORT_CLICKED, (void *)(uintptr_t)min);
    return btn;
}

static void build_duration_options(lv_obj_t *list)
{
    lv_obj_t *row;

    (void)ui_voyage_section(list, "LEG LENGTH");

    row = box(list);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_bottom(row, 3, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, 8, 0);

    s_dur_btns[0] = make_dur_btn(row, 15, "SHORT HOP");
    s_dur_btns[1] = make_dur_btn(row, 25, "STEADY");
    s_dur_btns[2] = make_dur_btn(row, 45, "LONG HAUL");
}

static lv_obj_t *round_parch_btn(lv_obj_t *parent, const lv_image_dsc_t *ico, void *user)
{
    lv_obj_t *btn = lv_button_create(parent);
    lv_obj_t *img;

    ui_strip(btn);
    ui_clickable(btn);
    ui_style_parch_button(btn);
    lv_obj_set_size(btn, 38, 38);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
    img = ui_icon(btn, ico, 22, COL_V_NAVY);
    lv_obj_center(img);
    lv_obj_add_event_cb(btn, on_goal_nudge, LV_EVENT_SHORT_CLICKED, user);
    return btn;
}

static void build_goal_stepper(lv_obj_t *list)
{
    lv_obj_t *card;
    lv_obj_t *mid;

    (void)ui_voyage_section(list, "DAILY TREASURE");

    card = box(list);
    ui_style_plank(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 58);
    lv_obj_set_style_pad_hor(card, 8, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    (void)round_parch_btn(card, &ui_ico_minus, (void *)(intptr_t)-30);

    mid = box(card);
    lv_obj_set_size(mid, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    s_goal_val = ui_label(mid, "150 min", &ui_font_fredoka_22, COL_V_DEEP);
    s_goal_sub = ui_label(mid, "2h 30m a day - about 6 legs", &ui_font_dm_bold_11, COL_V_RUST);

    (void)round_parch_btn(card, &ui_ico_plus, (void *)(intptr_t)+30);
}

static void build_auto_break_toggle(lv_obj_t *list)
{
    lv_obj_t *card = lv_button_create(list);
    lv_obj_t *medal;
    lv_obj_t *mid;

    ui_strip(card);
    ui_clickable(card);
    ui_style_plank(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, 60);
    lv_obj_set_style_pad_left(card, 12, 0);
    lv_obj_set_style_pad_right(card, 18, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    medal = box(card);
    ui_style_brass_medal(medal);
    lv_obj_set_size(medal, 38, 38);
    {
        lv_obj_t *ico = ui_icon(medal, &ui_focus_ico_anchor, 20, 0xF8E9C4);
        lv_obj_center(ico);
    }

    mid = box(card);
    lv_obj_set_flex_grow(mid, 1);
    lv_obj_set_height(mid, LV_SIZE_CONTENT);
    lv_obj_set_style_margin_left(mid, 12, 0);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
    (void)ui_label(mid, "Drop anchor automatically", &ui_font_home_button, COL_V_DEEP);
    (void)ui_label(mid, "Start the rest right after each leg", &ui_font_dm_11, COL_V_MUTED);

    s_break_sw = box(card);
    lv_obj_set_style_pad_all(s_break_sw, 3, 0);
    s_break_knob = box(s_break_sw);
    lv_obj_set_style_shadow_width(s_break_knob, 1, 0);
    lv_obj_set_style_shadow_offset_y(s_break_knob, 1, 0);
    lv_obj_set_style_shadow_color(s_break_knob, ui_col(0x3C280F), 0);
    lv_obj_set_style_shadow_opa(s_break_knob, (lv_opa_t)115, 0);
    ui_style_voyage_switch(s_break_sw, s_break_knob, s_auto_break);
    lv_obj_align(s_break_knob, LV_ALIGN_LEFT_MID, s_auto_break ? 20 : 0, 0);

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

    voyage_root(root);
    ui_title_bar_voyage(root, "CAPTAIN'S WATCH", "Voyage plan", on_back_focus, NULL, NULL);

    list = box(root);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_height(list, 370);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_margin_top(list, 8, 0);
    lv_obj_set_style_pad_bottom(list, 4, 0);
    lv_obj_set_style_pad_row(list, 7, 0);
    enable_vertical_scroll(list);

    build_routine_hero(list);
    build_duration_options(list);
    build_goal_stepper(list);
    build_auto_break_toggle(list);

    update_settings_labels();
}

static void exit_focus_settings(void)
{
    uint8_t i;

    voyage_root_exit();
    s_routine_val = NULL;
    for (i = 0; i < 4; i++) {
        s_plan_sails[i] = NULL;
        s_plan_sail_labs[i] = NULL;
    }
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
