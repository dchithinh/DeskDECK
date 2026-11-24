#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_fonts.h"
#include "ui_theme.h"

#include "lvgl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void scr_focus_test_set_now(time_t now);
extern void deck_test_time_begin(uint64_t monotonic_ms);
extern void deck_test_time_tick(time_t wall_s, uint64_t monotonic_ms);
extern int sim_restart_count(void);

#define TEST_HOR 480
#define TEST_VER 480

static uint8_t s_draw_buf[TEST_HOR * TEST_VER * 4];

static void require_true(int condition, const char *message);

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    (void)area;
    (void)px_map;
    lv_display_flush_ready(disp);
}

static void pump(void)
{
    unsigned i;

    for (i = 0; i < 8; i++) {
        (void)lv_timer_handler();
    }
    lv_obj_update_layout(lv_screen_active());
}

static void settle_screen(void)
{
    lv_obj_t *root = ui_content();

    lv_anim_delete(root, NULL);
    lv_obj_set_style_translate_x(root, 0, 0);
    lv_obj_set_style_translate_y(root, 0, 0);
    lv_obj_set_style_transform_scale(root, 256, 0);
    lv_obj_set_style_opa(root, LV_OPA_COVER, 0);
    lv_obj_update_layout(lv_screen_active());
}

static lv_obj_t *find_label(lv_obj_t *obj, const char *text)
{
    uint32_t i;
    uint32_t count;

    if (lv_obj_get_class(obj) == &lv_label_class && strcmp(lv_label_get_text(obj), text) == 0) {
        return obj;
    }

    count = lv_obj_get_child_count(obj);
    for (i = 0; i < count; i++) {
        lv_obj_t *found = find_label(lv_obj_get_child(obj, i), text);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static lv_obj_t *find_label_with_font(lv_obj_t *obj, const char *text, const lv_font_t *font)
{
    uint32_t i;

    if (lv_obj_get_class(obj) == &lv_label_class &&
        strcmp(lv_label_get_text(obj), text) == 0 &&
        lv_obj_get_style_text_font(obj, 0) == font) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = find_label_with_font(lv_obj_get_child(obj, i), text, font);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static void assert_label_inside_parent(lv_obj_t *label, const char *name)
{
    lv_area_t text_area;
    lv_area_t parent_area;
    char message[96];

    require_true(label != NULL, name);
    lv_obj_get_coords(label, &text_area);
    lv_obj_get_coords(lv_obj_get_parent(label), &parent_area);
    snprintf(message, sizeof(message), "%s is not clipped", name);
    require_true(text_area.x1 >= parent_area.x1 && text_area.x2 <= parent_area.x2 &&
                 text_area.y1 >= parent_area.y1 && text_area.y2 <= parent_area.y2, message);
}

static lv_obj_t *find_slider(lv_obj_t *obj)
{
    uint32_t i;
    uint32_t count;

    if (lv_obj_get_class(obj) == &lv_slider_class) {
        return obj;
    }

    count = lv_obj_get_child_count(obj);
    for (i = 0; i < count; i++) {
        lv_obj_t *found = find_slider(lv_obj_get_child(obj, i));
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static void require_true(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "[FAIL] %s\n", message);
        exit(1);
    }
}

static lv_obj_t *find_class(lv_obj_t *obj, const lv_obj_class_t *cls)
{
    uint32_t i;

    if (lv_obj_get_class(obj) == cls) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = find_class(lv_obj_get_child(obj, i), cls);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static lv_obj_t *find_button_with_label(lv_obj_t *obj, const char *text)
{
    uint32_t i;

    if (lv_obj_get_class(obj) == &lv_button_class && find_label(obj, text) != NULL) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = find_button_with_label(lv_obj_get_child(obj, i), text);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static void assert_text_column_inside_row(lv_obj_t *scope, const char *text)
{
    lv_obj_t *label = find_label(scope, text);
    lv_obj_t *column;
    lv_obj_t *row;
    lv_area_t column_area;
    lv_area_t row_area;
    char message[128];

    require_true(label != NULL, "text column label is present");
    column = lv_obj_get_parent(label);
    row = lv_obj_get_parent(column);
    lv_obj_get_coords(column, &column_area);
    lv_obj_get_coords(row, &row_area);
    snprintf(message, sizeof(message), "%s text column stays inside its row", text);
    require_true(column_area.y1 >= row_area.y1 && column_area.y2 <= row_area.y2, message);
}

static lv_obj_t *open_tab(const char *name, const char *marker, unsigned marker_parents)
{
    lv_obj_t *tab_label = find_label(lv_screen_active(), name);
    lv_obj_t *marker_label;
    lv_obj_t *view;
    unsigned i;

    require_true(tab_label != NULL, "tab label is present");
    lv_obj_send_event(lv_obj_get_parent(tab_label), LV_EVENT_SHORT_CLICKED, NULL);
    pump();

    marker_label = find_label(lv_screen_active(), marker);
    require_true(marker_label != NULL, "selected tab content is present");
    view = marker_label;
    for (i = 0; i < marker_parents; i++) {
        view = lv_obj_get_parent(view);
    }
    return view;
}

static void assert_scroll_reaches_last_child(lv_obj_t *view, const char *name)
{
    int32_t before;
    int32_t after;
    char message[128];

    lv_obj_update_layout(view);
    snprintf(message, sizeof(message), "%s accepts touch input for drag scrolling", name);
    require_true(lv_obj_is_clickable(view), message);
    before = lv_obj_get_scroll_bottom(view);
    snprintf(message, sizeof(message), "%s has overflow to scroll", name);
    require_true(before > 0, message);

    lv_obj_scroll_to_y(view, INT32_MAX, LV_ANIM_OFF);
    lv_obj_update_layout(view);
    after = lv_obj_get_scroll_bottom(view);
    printf("[LAYOUT] %s height=%ld overflow=%ld bottom_after_scroll=%ld\n",
           name, (long)lv_obj_get_height(view), (long)before, (long)after);
    snprintf(message, sizeof(message), "%s can scroll all the way to its last child", name);
    require_true(after == 0, message);
}

int main(void)
{
    lv_display_t *disp;
    lv_obj_t *today_view;
    lv_obj_t *week_view;
    lv_obj_t *settings_list;
    lv_obj_t *brightness_slider;
    lv_obj_t *marker;
    deck_id_t settings_id;
    deck_obj_t settings_before;
    deck_obj_t settings_after_drag;
    deck_obj_t settings_after_release;
    uint8_t backlight_before;
    lv_area_t list_area;
    lv_area_t root_area;

    lv_init();
    disp = lv_display_create(TEST_HOR, TEST_VER);
    require_true(disp != NULL, "headless display is created");
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(disp, s_draw_buf, NULL, sizeof(s_draw_buf), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, flush_cb);

    board_init();
    require_true(board_display_start(), "display backend starts");
    hw_init();
    deck_init();
    ui_init();
    pump();

    {
        lv_obj_t *bar = lv_obj_get_child(lv_screen_active(), 0);
        lv_obj_t *right = lv_obj_get_child(bar, 1);
        lv_obj_t *wifi_icon = lv_obj_get_child(right, 0);
        deck_obj_t settings;
        deck_id_t sid = deck_find(DECK_TYPE_SETTINGS);

        require_true(deck_get_obj(sid, &settings), "header settings are readable");
        require_true(settings.attr.settings.wifi.state == DECK_WIFI_STATE_CONNECTED,
                     "simulator starts connected");
        require_true(!lv_obj_has_flag(wifi_icon, LV_OBJ_FLAG_HIDDEN),
                     "connected Wi-Fi icon is visible");
        require_true(lv_color_eq(lv_obj_get_style_image_recolor(wifi_icon, 0), ui_col(COL_LIME)),
                     "connected Wi-Fi icon uses theme green");

        settings.attr.settings.wifi.state = DECK_WIFI_STATE_DISCONNECTED;
        settings.attr.settings.wifi.on = false;
        require_true(deck_ingest(sid, &settings), "disconnect state is accepted");
        ui_chrome_paint();
        require_true(lv_obj_has_flag(wifi_icon, LV_OBJ_FLAG_HIDDEN),
                     "disconnected Wi-Fi icon is hidden");
    }

    ui_sm_post(EVENT_OPEN_FOCUS);
    pump();
    settle_screen();

    require_true(ui_sm_state() == STATE_FOCUS, "focus screen opens");

    {
        lv_obj_t *timer_min = find_label_with_font(lv_screen_active(), "25", &ui_font_sg_48);
        lv_obj_t *timer_status = find_label_with_font(lv_screen_active(), "Ready to Focus", &ui_font_dm_14);
        lv_obj_t *timer_session = find_label_with_font(lv_screen_active(), "LONG BREAK\nIN 4", &ui_font_dm_14);
        lv_obj_t *full_min = find_label_with_font(lv_screen_active(), "25", &ui_font_sg_174);
        lv_obj_t *full_sec = find_label_with_font(lv_screen_active(), "00", &ui_font_sg_68);
        lv_obj_t *full_overlay;
        lv_obj_t *timer_arc;
        lv_area_t orbit_area;
        lv_area_t start_area;

        require_true(timer_min != NULL, "timer digits match Figma 48px size");
        require_true(timer_status != NULL && timer_session != NULL, "timer supporting text matches Figma 14px size");
        require_true(full_min != NULL && full_sec != NULL, "full mode uses crisp native digits");
        timer_arc = lv_obj_get_parent(lv_obj_get_parent(lv_obj_get_parent(timer_min)));
        full_overlay = lv_obj_get_parent(lv_obj_get_parent(lv_obj_get_parent(full_min)));
        lv_obj_set_hidden(full_overlay, false);
        lv_obj_update_layout(lv_screen_active());
        assert_label_inside_parent(timer_min, "timer minutes");
        assert_label_inside_parent(timer_status, "timer status");
        assert_label_inside_parent(timer_session, "timer session");
        {
            lv_area_t face_area;
            lv_area_t clock_area;
            lv_area_t status_area;
            lv_area_t countdown_area;
            lv_obj_t *clock = lv_obj_get_parent(timer_min);
            lv_obj_get_coords(lv_obj_get_parent(clock), &face_area);
            lv_obj_get_coords(clock, &clock_area);
            lv_obj_get_coords(timer_status, &status_area);
            lv_obj_get_coords(timer_session, &countdown_area);
            printf("[LAYOUT] Timer vertical status=%ld..%ld clock=%ld..%ld countdown=%ld..%ld\n",
                   (long)status_area.y1, (long)status_area.y2,
                   (long)clock_area.y1, (long)clock_area.y2,
                   (long)countdown_area.y1, (long)countdown_area.y2);
            printf("[LAYOUT] Timer face center=(%ld,%ld) clock center=(%ld,%ld) clock width=%ld\n",
                   (long)(face_area.x1 + face_area.x2),
                   (long)(face_area.y1 + face_area.y2),
                   (long)(clock_area.x1 + clock_area.x2),
                   (long)(clock_area.y1 + clock_area.y2),
                   (long)(clock_area.x2 - clock_area.x1 + 1));
            require_true(abs((clock_area.y1 + clock_area.y2) - (face_area.y1 + face_area.y2)) <= 1,
                         "firmware time is vertically centered in timer circle");
            require_true(status_area.y2 < clock_area.y1 && clock_area.y2 < countdown_area.y1,
                         "centered time does not overlap status or countdown");
        }
        assert_label_inside_parent(full_min, "full-mode minutes");
        assert_label_inside_parent(full_sec, "full-mode seconds");
        {
            lv_obj_t *seconds_cap = find_label(full_overlay, "SECONDS");
            lv_obj_t *remaining_cap = find_label(full_overlay, "REMAINING");
            lv_area_t sec0;
            lv_area_t rem0;
            lv_area_t sec1;
            lv_area_t rem1;

            require_true(seconds_cap != NULL && remaining_cap != NULL,
                         "full mode has Seconds and Remaining captions");
            lv_obj_get_coords(seconds_cap, &sec0);
            lv_obj_get_coords(remaining_cap, &rem0);
            lv_label_set_text(full_sec, "11");
            lv_obj_update_layout(lv_screen_active());
            lv_obj_get_coords(seconds_cap, &sec1);
            lv_obj_get_coords(remaining_cap, &rem1);
            require_true(sec0.x1 == sec1.x1 && rem0.x1 == rem1.x1,
                         "full-mode Seconds/Remaining stay put for narrow digits");
            lv_label_set_text(full_sec, "88");
            lv_obj_update_layout(lv_screen_active());
            lv_obj_get_coords(seconds_cap, &sec1);
            lv_obj_get_coords(remaining_cap, &rem1);
            require_true(sec0.x1 == sec1.x1 && rem0.x1 == rem1.x1,
                         "full-mode Seconds/Remaining stay put for wide digits");
            lv_label_set_text(full_sec, "00");
            lv_obj_update_layout(lv_screen_active());
        }
        lv_obj_set_hidden(full_overlay, true);
        lv_obj_get_coords(timer_arc, &orbit_area);
        lv_obj_get_coords(lv_obj_get_parent(find_label(lv_screen_active(), "Start")), &start_area);
        printf("[LAYOUT] Focus orbit=(%ld,%ld)-(%ld,%ld) Start=(%ld,%ld)-(%ld,%ld)\n",
               (long)orbit_area.x1, (long)orbit_area.y1, (long)orbit_area.x2, (long)orbit_area.y2,
               (long)start_area.x1, (long)start_area.y1, (long)start_area.x2, (long)start_area.y2);
        require_true(orbit_area.x2 - orbit_area.x1 + 1 >= 210 &&
                     orbit_area.x1 + orbit_area.x2 >= 477 && orbit_area.x1 + orbit_area.x2 <= 481 &&
                     orbit_area.y1 + orbit_area.y2 >= 541 && orbit_area.y1 + orbit_area.y2 <= 545,
                     "larger timer ring stays centered in its space");
        require_true(lv_obj_get_style_arc_width(timer_arc, LV_PART_MAIN) == 11 &&
                     lv_obj_get_style_arc_width(timer_arc, LV_PART_INDICATOR) == 11,
                     "timer progress ring matches Figma stroke");
        require_true(start_area.y1 == 405 && start_area.y2 == 458 && start_area.y1 - orbit_area.y2 >= 10,
                     "Start button has space below the larger ring");
    }

    {
        deck_id_t fid = deck_find(DECK_TYPE_FOCUS);
        deck_obj_t focus;
        lv_obj_t *tab;

        require_true(find_label(lv_screen_active(), "Start") != NULL, "fresh work shows Start");
        require_true(deck_get_obj(fid, &focus), "Focus timer is readable for navigation test");
        focus.attr.focus.timer.phase = DECK_FOCUS_WORK;
        focus.attr.focus.timer.run = true;
        focus.attr.focus.timer.remain_s = 100;
        require_true(deck_ingest(fid, &focus), "running timer is accepted");
        ui_sm_post(EVENT_TICK);
        require_true(find_label(lv_screen_active(), "Stay Focused") != NULL, "running work shows Stay Focused");
        require_true(find_label(lv_screen_active(), "Pause") != NULL, "running work shows Pause");

        tab = find_label(lv_screen_active(), "Today");
        lv_obj_send_event(lv_obj_get_parent(tab), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(fid, &focus), "timer is readable after Today switch");
        require_true(!focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "leaving Timer for Today pauses without losing time");
        tab = find_label(lv_screen_active(), "Timer");
        lv_obj_send_event(lv_obj_get_parent(tab), LV_EVENT_SHORT_CLICKED, NULL);
        ui_sm_post(EVENT_TICK);
        require_true(find_label(lv_screen_active(), "Paused") != NULL, "paused work shows Paused");
        require_true(find_label(lv_screen_active(), "Resume") != NULL, "partial paused work shows Resume");
        require_true(find_label(lv_screen_active(), "Start") == NULL, "partial paused work does not show Start");

        lv_obj_send_event(lv_obj_get_parent(find_label(lv_screen_active(), "Resume")), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(fid, &focus) && focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "Resume continues the retained timer");
        tab = find_label(lv_screen_active(), "Week");
        lv_obj_send_event(lv_obj_get_parent(tab), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(fid, &focus) && !focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "leaving Timer for Week pauses without losing time");
        tab = find_label(lv_screen_active(), "Timer");
        lv_obj_send_event(lv_obj_get_parent(tab), LV_EVENT_SHORT_CLICKED, NULL);
        ui_sm_post(EVENT_TICK);
        lv_obj_send_event(lv_obj_get_parent(find_label(lv_screen_active(), "Resume")), LV_EVENT_SHORT_CLICKED, NULL);
        ui_sm_post(EVENT_OPEN_FOCUS_SETTINGS);
        pump();
        settle_screen();
        require_true(deck_get_obj(fid, &focus) && !focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "leaving Timer for settings pauses without losing time");
        require_true(find_label(lv_screen_active(), "Focus Settings") != NULL, "settings title uses approved case");
        require_true(find_label(lv_screen_active(), "Focus - Short Break - Long Break") != NULL,
                     "settings routine uses approved case");
        ui_sm_post(EVENT_OPEN_FOCUS);
        pump();
        ui_sm_post(EVENT_TICK);
        lv_obj_send_event(lv_obj_get_parent(find_label(lv_screen_active(), "Resume")), LV_EVENT_SHORT_CLICKED, NULL);
        ui_sm_post(EVENT_OPEN_HOME);
        pump();
        require_true(deck_get_obj(fid, &focus) && !focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "leaving Timer for Home keeps timer paused");
        ui_sm_post(EVENT_OPEN_FOCUS);
        pump();
        require_true(deck_get_obj(fid, &focus), "timer is readable for label states");
        focus.attr.focus.timer.run = false;
        focus.attr.focus.timer.remain_s = 0;
        focus.attr.focus.history.cycle_position = 2;
        require_true(deck_ingest(fid, &focus), "completed timer and cycle are accepted");
        ui_sm_post(EVENT_TICK);
        require_true(find_label(lv_screen_active(), "Again") != NULL, "completed work shows Again");
        require_true(find_label(lv_screen_active(), "LONG BREAK\nIN 2") != NULL,
                     "long-break countdown follows cycle position");
        require_true(deck_action(fid, DECK_ACT_RESET, NULL), "reset timer after navigation test");
        require_true(deck_get_obj(fid, &focus), "reset timer is readable");
        focus.attr.focus.history.cycle_position = 0;
        require_true(deck_ingest(fid, &focus), "restore initial cycle after navigation test");
        ui_sm_post(EVENT_TICK);
    }

    today_view = open_tab("Today", "FOCUSED TODAY", 3);
    require_true(find_label(today_view, "0h 0m") != NULL, "Today starts with zero real focus time");
    {
        deck_id_t fid = deck_find(DECK_TYPE_FOCUS);
        deck_obj_t fobj;
        time_t now = time(NULL);
        uint8_t weekday;
        uint32_t today_key = deck_focus_date_key(now);
        uint32_t week_key = deck_focus_week_key(now);
        uint32_t week_days[DECK_FOCUS_WEEK_DAYS];
        require_true(deck_focus_week_days(week_key, week_days), "current week days are valid");
        weekday = 0;
        while (weekday < 7 && week_days[weekday] != today_key) {
            weekday++;
        }
        require_true(weekday < 7, "today is in the current focus week");
        require_true(deck_get_obj(fid, &fobj), "Focus object is readable");
        fobj.attr.focus.history.week_key = week_key;
        fobj.attr.focus.history.days[weekday].date_key = today_key;
        fobj.attr.focus.history.days[weekday].minutes = 45;
        fobj.attr.focus.history.days[weekday].sessions = 3;
        fobj.attr.focus.history.days[weekday].best_minutes = 15;
        fobj.attr.focus.history.days[weekday].best_hhmm = 1000;
        fobj.attr.focus.history.recent_count = 3;
        for (int i = 0; i < 3; i++) {
            fobj.attr.focus.history.recent[i].date_key = today_key;
            fobj.attr.focus.history.recent[i].minutes = 15;
            fobj.attr.focus.history.recent[i].hhmm = (uint16_t)(1000 + i);
        }
        require_true(deck_ingest(fid, &fobj), "Focus history ingest succeeds");
        lv_tick_inc(210);
        pump();
        require_true(find_label(today_view, "0h 45m") != NULL, "Today reads backend history");
        scr_focus_test_set_now(now + 86400);
        lv_tick_inc(210);
        pump();
        require_true(find_label(today_view, "0h 0m") != NULL,
                     "idle Today refreshes after local midnight without a Focus sequence change");
        scr_focus_test_set_now(0);
        lv_tick_inc(210);
        pump();
    }
    assert_text_column_inside_row(today_view, "Focus session");
    assert_scroll_reaches_last_child(today_view, "Today");

    week_view = open_tab("Week", "THIS WEEK", 3);
    require_true(find_label(week_view, "0h 45m") != NULL, "Week reads backend history");
    scr_focus_test_set_now(60);
    lv_tick_inc(210);
    pump();
    require_true(find_label(week_view, "0h 45m") != NULL,
                 "Week keeps restored minutes while wall clock is still epoch");
    {
        deck_id_t sid = deck_find(DECK_TYPE_SETTINGS);
        deck_obj_t settings;
        lv_obj_t *bar = lv_obj_get_child(lv_screen_active(), 0);

        deck_test_time_begin(200000);
        deck_test_time_tick(60, 201000);
        require_true(deck_get_obj(sid, &settings), "settings clock is readable");
        require_true(settings.attr.settings.time.hour > 23,
                     "epoch wall clock is not published as a civil time");
        ui_chrome_paint();
        require_true(find_label(bar, "--:--") != NULL,
                     "header clock stays unset until time is trusted");
    }
    scr_focus_test_set_now(0);
    assert_scroll_reaches_last_child(week_view, "Week");

    {
        lv_obj_t *timer_tab = find_label(lv_screen_active(), "Timer");
        deck_id_t fid = deck_find(DECK_TYPE_FOCUS);
        deck_obj_t fobj;
        lv_obj_t *meta;
        lv_obj_t *overlay;
        require_true(timer_tab != NULL, "Timer tab exists");
        lv_obj_send_event(lv_obj_get_parent(timer_tab), LV_EVENT_SHORT_CLICKED, NULL);
        pump();
        require_true(deck_get_obj(fid, &fobj), "Focus timer is readable");
        fobj.attr.focus.timer.phase = DECK_FOCUS_WORK;
        fobj.attr.focus.timer.run = true;
        fobj.attr.focus.timer.remain_s = 100;
        require_true(deck_ingest(fid, &fobj), "running Focus timer ingest succeeds");
        lv_tick_inc(11000);
        pump();
        meta = find_label(lv_screen_active(), "FOCUS SESSION 1");
        require_true(meta != NULL, "ambient Focus overlay exists");
        overlay = lv_obj_get_parent(lv_obj_get_parent(meta));
        require_true(!lv_obj_has_flag(overlay, LV_OBJ_FLAG_HIDDEN), "ambient overlay appears for work");
        require_true(deck_get_obj(fid, &fobj), "Focus timer is readable after idle");
        fobj.attr.focus.timer.phase = DECK_FOCUS_SHORT_BREAK;
        fobj.attr.focus.timer.run = true;
        fobj.attr.focus.timer.remain_s = 300;
        require_true(deck_ingest(fid, &fobj), "short break ingest succeeds");
        lv_tick_inc(210);
        pump();
        require_true(lv_obj_has_flag(overlay, LV_OBJ_FLAG_HIDDEN), "ambient Focus overlay hides for a break");
    }

    ui_sm_post(EVENT_OPEN_FOCUS_SETTINGS);
    pump();
    settle_screen();
    require_true(ui_sm_state() == STATE_FOCUS_SETTINGS, "focus settings opens");
    {
        deck_obj_t focus_settings;
        lv_obj_t *duration = find_label(lv_screen_active(), "45 min");
        lv_obj_t *auto_label = find_label(lv_screen_active(), "Auto-start breaks");
        require_true(duration != NULL && auto_label != NULL, "Focus setting controls are present");
        lv_obj_send_event(lv_obj_get_parent(duration), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(deck_find(DECK_TYPE_FOCUS), &focus_settings), "Focus settings are readable");
        require_true(focus_settings.attr.focus.settings.work_min == 45, "duration action updates backend");
        lv_obj_send_event(lv_obj_get_parent(lv_obj_get_parent(auto_label)), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(deck_find(DECK_TYPE_FOCUS), &focus_settings), "Focus settings remain readable");
        require_true(!focus_settings.attr.focus.settings.auto_start_breaks, "auto-break action updates backend");
    }
    marker = find_label(lv_screen_active(), "YOUR ROUTINE");
    require_true(marker != NULL, "settings content is present");
    assert_text_column_inside_row(lv_screen_active(), "YOUR ROUTINE");
    assert_text_column_inside_row(lv_screen_active(), "Auto-start breaks");
    settings_list = lv_obj_get_parent(lv_obj_get_parent(lv_obj_get_parent(marker)));
    lv_obj_get_coords(settings_list, &list_area);
    lv_obj_get_coords(ui_content(), &root_area);
    printf("[LAYOUT] Settings list=(%ld,%ld)-(%ld,%ld), root bottom=%ld\n",
           (long)list_area.x1, (long)list_area.y1, (long)list_area.x2, (long)list_area.y2,
           (long)root_area.y2);
    require_true(list_area.y2 <= root_area.y2 - 18, "settings list stays above the screen bottom padding");

    ui_sm_post(EVENT_OPEN_HOME);
    pump();
    ui_sm_post(EVENT_OPEN_SETTINGS);
    pump();
    settle_screen();
    require_true(ui_sm_state() == STATE_SETTINGS, "panel settings opens");
    brightness_slider = find_slider(lv_screen_active());
    require_true(brightness_slider != NULL, "brightness slider is present");
    settings_id = deck_find(DECK_TYPE_SETTINGS);
    require_true(settings_id != DECK_ID_NONE, "settings model is present");
    require_true(deck_get_obj(settings_id, &settings_before), "initial brightness is readable");
    backlight_before = hw_backlight_get();
    lv_tick_inc(50);
    lv_slider_set_value(brightness_slider, 64, LV_ANIM_OFF);
    lv_obj_send_event(brightness_slider, LV_EVENT_VALUE_CHANGED, NULL);
    require_true(deck_get_obj(settings_id, &settings_after_drag), "brightness after drag is readable");
    require_true(settings_after_drag.attr.settings.display.backlight_pct ==
                 settings_before.attr.settings.display.backlight_pct,
                 "brightness drag does not mutate persisted settings");
    require_true(hw_backlight_get() == 64,
                 "brightness drag previews the panel backlight after the rate limit");
    lv_obj_send_event(brightness_slider, LV_EVENT_RELEASED, NULL);
    require_true(deck_get_obj(settings_id, &settings_after_release), "brightness after release is readable");
    require_true(settings_after_release.attr.settings.display.backlight_pct == 64,
                 "brightness release commits the selected value");
    require_true(hw_backlight_get() == 64, "brightness release writes the panel backlight");

    ui_sm_post(EVENT_OPEN_WIFI);
    pump();
    settle_screen();
    require_true(ui_sm_state() == STATE_WIFI, "Wi-Fi screen opens");
    require_true(find_label(lv_screen_active(), "Scan") != NULL ||
                    find_label(lv_screen_active(), "Scanning...") != NULL,
            "Wi-Fi Scan control is present");
    require_true(find_label(lv_screen_active(), "Desk Network") != NULL,
            "Wi-Fi in-range list is present");
    require_true(find_class(lv_screen_active(), &lv_dropdown_class) == NULL,
            "Wi-Fi list is not a dropdown");

    ui_sm_post(EVENT_OPEN_SETTINGS);
    pump();
    ui_sm_post(EVENT_OPEN_INFO);
    pump();
    settle_screen();
    require_true(ui_sm_state() == STATE_INFO, "panel info opens");
    require_true(find_label(lv_screen_active(), "System ready") == NULL,
            "panel info has no System ready copy");
    require_true(find_button_with_label(lv_screen_active(), "Reboot") != NULL,
            "panel info has a Reboot button");
    lv_obj_send_event(find_button_with_label(lv_screen_active(), "Reboot"),
            LV_EVENT_SHORT_CLICKED, NULL);
    pump();
    require_true(sim_restart_count() == 1, "Reboot requests a panel restart");

    puts("[PASS] Focus Today, Week, and Settings layouts are reachable");
    return 0;
}
