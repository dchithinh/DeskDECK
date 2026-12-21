#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_fonts.h"
#include "ui_theme.h"
#include "ui_focus_art.h"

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

static void assert_view_fits(lv_obj_t *view, const char *name)
{
    char message[128];

    lv_obj_update_layout(view);
    printf("[LAYOUT] %s height=%ld scroll_bottom=%ld\n", name, (long)lv_obj_get_height(view),
           (long)lv_obj_get_scroll_bottom(view));
    snprintf(message, sizeof(message), "%s fits the 480px screen without hidden rows", name);
    require_true(lv_obj_get_scroll_bottom(view) <= 0, message);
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
        lv_obj_t *timer_min = find_label_with_font(lv_screen_active(), "25", &ui_font_fredoka_40);
        lv_obj_t *timer_status = find_label_with_font(lv_screen_active(), "Ready to sail", &ui_font_fredoka_11);
        lv_obj_t *timer_session = find_label_with_font(lv_screen_active(), "LEG 1 OF 4", &ui_font_home_brand);
        lv_obj_t *dial;
        lv_obj_t *start_lab;
        lv_obj_t *start_btn;
        lv_area_t dial_area;
        lv_area_t start_area;

        require_true(timer_min != NULL, "voyage dial digits use Fredoka 40 (figma .voyage-face strong)");
        require_true(timer_status != NULL && timer_session != NULL,
                     "voyage status and leg caption match figma (Fredoka 11 / caps)");
        require_true(find_label(lv_screen_active(), "Leg 1 of 4 - bound for Lantern Isle") == NULL,
                     "full-screen chart is not built until it is shown (saves internal RAM)");
        dial = lv_obj_get_parent(lv_obj_get_parent(lv_obj_get_parent(timer_min)));
        lv_obj_update_layout(lv_screen_active());
        assert_label_inside_parent(timer_min, "timer minutes");
        assert_label_inside_parent(timer_status, "timer status");
        assert_label_inside_parent(timer_session, "timer leg caption");
        {
            lv_area_t face_area;
            lv_area_t clock_area;
            lv_area_t status_area;
            lv_area_t leg_area;
            lv_obj_t *clock = lv_obj_get_parent(timer_min);
            lv_obj_get_coords(lv_obj_get_parent(clock), &face_area);
            lv_obj_get_coords(clock, &clock_area);
            lv_obj_get_coords(timer_status, &status_area);
            lv_obj_get_coords(timer_session, &leg_area);
            printf("[LAYOUT] Voyage face status=%ld..%ld clock=%ld..%ld leg=%ld..%ld\n",
                   (long)status_area.y1, (long)status_area.y2, (long)clock_area.y1,
                   (long)clock_area.y2, (long)leg_area.y1, (long)leg_area.y2);
            require_true(abs((clock_area.x1 + clock_area.x2) - (face_area.x1 + face_area.x2)) <= 2,
                         "voyage time is horizontally centered in the dial face");
            require_true(status_area.y2 < clock_area.y1 && clock_area.y2 < leg_area.y1,
                         "voyage status, time and leg caption do not overlap");
        }
        lv_obj_get_coords(dial, &dial_area);
        start_lab = find_label(lv_screen_active(), "Set sail");
        require_true(start_lab != NULL, "start button reads Set sail");
        start_btn = lv_obj_get_parent(start_lab);
        lv_obj_get_coords(start_btn, &start_area);
        printf("[LAYOUT] Voyage dial=(%ld,%ld)-(%ld,%ld) Start=(%ld,%ld)-(%ld,%ld)\n",
               (long)dial_area.x1, (long)dial_area.y1, (long)dial_area.x2, (long)dial_area.y2,
               (long)start_area.x1, (long)start_area.y1, (long)start_area.x2, (long)start_area.y2);
        require_true(dial_area.x2 - dial_area.x1 + 1 == 214 &&
                     dial_area.x1 + dial_area.x2 >= 477 && dial_area.x1 + dial_area.x2 <= 481,
                     "voyage dial is 214px and centered");
        {
            lv_obj_t *wake = NULL;
            uint32_t i;
            for (i = 0; i < lv_obj_get_child_count(dial); i++) {
                lv_obj_t *c = lv_obj_get_child(dial, (int32_t)i);
                if (lv_obj_check_type(c, &lv_arc_class) &&
                    lv_obj_get_style_arc_width(c, LV_PART_INDICATOR) == 4) {
                    wake = c;
                }
            }
            require_true(wake != NULL, "coral wake arc matches figma 4px stroke");
        }
        require_true(start_area.x2 - start_area.x1 + 1 == 184 && start_area.y2 - start_area.y1 + 1 == 48,
                     "start button is 184x48 so every label fits");
        require_true(start_area.y1 - dial_area.y2 >= 30 && start_area.y2 <= 466,
                     "start button sits below the island strip inside the screen");
        {
            lv_area_t ico;
            lv_area_t lab;
            lv_obj_get_coords(lv_obj_get_child(start_btn, 0), &ico);
            lv_obj_get_coords(start_lab, &lab);
            require_true(abs((ico.x1 - start_area.x1) - (start_area.x2 - lab.x2)) <= 2,
                         "start icon and label are centered in the button");
        }
    }

    {
        deck_id_t fid = deck_find(DECK_TYPE_FOCUS);
        deck_obj_t focus;
        lv_obj_t *tab;

        require_true(find_label(lv_screen_active(), "Set sail") != NULL, "fresh work shows Set sail");
        require_true(deck_get_obj(fid, &focus), "Focus timer is readable for navigation test");
        focus.attr.focus.timer.phase = DECK_FOCUS_WORK;
        focus.attr.focus.timer.run = true;
        focus.attr.focus.timer.remain_s = 100;
        require_true(deck_ingest(fid, &focus), "running timer is accepted");
        ui_sm_post(EVENT_TICK);
        require_true(find_label(lv_screen_active(), "Under way") != NULL, "running work shows Under way");
        require_true(find_label(lv_screen_active(), "Drop anchor") != NULL, "running work shows Drop anchor");

        tab = find_label(lv_screen_active(), "Logbook");
        lv_obj_send_event(lv_obj_get_parent(tab), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(fid, &focus), "timer is readable after Logbook switch");
        require_true(!focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "leaving Voyage for Logbook pauses without losing time");
        tab = find_label(lv_screen_active(), "Voyage");
        lv_obj_send_event(lv_obj_get_parent(tab), LV_EVENT_SHORT_CLICKED, NULL);
        ui_sm_post(EVENT_TICK);
        require_true(find_label(lv_screen_active(), "At anchor") != NULL, "paused work shows At anchor");
        require_true(find_label(lv_screen_active(), "Weigh anchor") != NULL, "partial paused work shows Weigh anchor");
        require_true(find_label(lv_screen_active(), "Set sail") == NULL, "partial paused work does not show Set sail");

        lv_obj_send_event(lv_obj_get_parent(find_label(lv_screen_active(), "Weigh anchor")), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(fid, &focus) && focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "Weigh anchor continues the retained timer");
        tab = find_label(lv_screen_active(), "Chart");
        lv_obj_send_event(lv_obj_get_parent(tab), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(fid, &focus) && !focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "leaving Voyage for Chart pauses without losing time");
        tab = find_label(lv_screen_active(), "Voyage");
        lv_obj_send_event(lv_obj_get_parent(tab), LV_EVENT_SHORT_CLICKED, NULL);
        ui_sm_post(EVENT_TICK);
        lv_obj_send_event(lv_obj_get_parent(find_label(lv_screen_active(), "Weigh anchor")), LV_EVENT_SHORT_CLICKED, NULL);
        ui_sm_post(EVENT_OPEN_FOCUS_SETTINGS);
        pump();
        settle_screen();
        require_true(deck_get_obj(fid, &focus) && !focus.attr.focus.timer.run && focus.attr.focus.timer.remain_s == 100,
                     "leaving Timer for settings pauses without losing time");
        require_true(find_label(lv_screen_active(), "Voyage plan") != NULL, "settings title is Voyage plan");
        require_true(find_label(lv_screen_active(), "Short rest") != NULL &&
                     find_label(lv_screen_active(), "Long break") != NULL,
                     "one-cycle legend explains the strip");
        ui_sm_post(EVENT_OPEN_FOCUS);
        pump();
        ui_sm_post(EVENT_TICK);
        lv_obj_send_event(lv_obj_get_parent(find_label(lv_screen_active(), "Weigh anchor")), LV_EVENT_SHORT_CLICKED, NULL);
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
        require_true(find_label(lv_screen_active(), "Sail again") != NULL, "completed work shows Sail again");
        require_true(find_label(lv_screen_active(), "Landfall!") != NULL, "completed work shows Landfall!");
        require_true(find_label(lv_screen_active(), "LEG 3 OF 4") != NULL,
                     "leg caption follows cycle position");
        require_true(deck_action(fid, DECK_ACT_RESET, NULL), "reset timer after navigation test");
        require_true(deck_get_obj(fid, &focus), "reset timer is readable");
        focus.attr.focus.history.cycle_position = 0;
        require_true(deck_ingest(fid, &focus), "restore initial cycle after navigation test");
        ui_sm_post(EVENT_TICK);
    }

    today_view = open_tab("Logbook", "SAILED TODAY", 3);
    require_true(find_label(today_view, "0h") != NULL && find_label(today_view, "00m") != NULL,
                 "Logbook starts with zero real focus time");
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
        require_true(find_label(today_view, "45m") != NULL, "Logbook reads backend history");
        require_true(find_label(today_view, "3 legs - 105 min to treasure") != NULL,
                     "Logbook counts legs and minutes left to the daily treasure");
        require_true(find_label(today_view, "Sailed 15 min") != NULL && find_label(today_view, "Leg 3") != NULL,
                     "ship's log lists sailed time and leg number");
        require_true(find_label(today_view, "1") != NULL && find_label(today_view, "3") != NULL,
                     "course numbers reached islands");
        scr_focus_test_set_now(now + 86400);
        lv_tick_inc(210);
        pump();
        require_true(find_label(today_view, "00m") != NULL,
                     "idle Logbook refreshes after local midnight without a Focus sequence change");
        scr_focus_test_set_now(0);
        lv_tick_inc(210);
        pump();
    }
    assert_text_column_inside_row(today_view, "SAILED TODAY");
    assert_view_fits(today_view, "Logbook");

    week_view = open_tab("Chart", "THIS WEEK", 3);
    require_true(find_label(week_view, "0h 45m") != NULL, "Chart reads backend history");
    require_true(find_label(week_view, "0h 45m / 10h") != NULL, "weekly crossing reads time against 10h");
    require_true(find_label(week_view, "3 legs at sea") != NULL, "Chart counts this week's legs");
    scr_focus_test_set_now(60);
    lv_tick_inc(210);
    pump();
    require_true(find_label(week_view, "0h 45m") != NULL,
                 "Chart keeps restored minutes while wall clock is still epoch");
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
    assert_view_fits(week_view, "Chart");

    {
        lv_obj_t *timer_tab = find_label(lv_screen_active(), "Voyage");
        deck_id_t fid = deck_find(DECK_TYPE_FOCUS);
        deck_obj_t fobj;
        lv_obj_t *meta;
        lv_obj_t *overlay;
        require_true(timer_tab != NULL, "Voyage tab exists");
        lv_obj_send_event(lv_obj_get_parent(timer_tab), LV_EVENT_SHORT_CLICKED, NULL);
        pump();
        require_true(deck_get_obj(fid, &fobj), "Focus timer is readable");
        fobj.attr.focus.timer.phase = DECK_FOCUS_WORK;
        fobj.attr.focus.timer.run = true;
        fobj.attr.focus.timer.remain_s = 100;
        require_true(deck_ingest(fid, &fobj), "running Focus timer ingest succeeds");
        lv_tick_inc(11000);
        pump();
        meta = find_label(lv_screen_active(), "Leg 1 of 4 - bound for Lantern Isle");
        require_true(meta != NULL, "full-screen chart appears after 10 s idle during work");
        overlay = lv_obj_get_parent(lv_obj_get_parent(meta));
        require_true(!lv_obj_is_hidden(overlay), "full-screen chart is visible");
        {
            lv_obj_t *full_overlay = overlay;
            lv_obj_t *digit0 = lv_obj_get_child(lv_obj_get_parent(lv_obj_get_child(full_overlay, 0)), 0);
            lv_obj_t *row = NULL;
            uint32_t i;
            (void)digit0;
            for (i = 0; i < lv_obj_get_child_count(full_overlay); i++) {
                lv_obj_t *c = lv_obj_get_child(full_overlay, (int32_t)i);
                if (lv_obj_get_child_count(c) == 5 && lv_obj_check_type(lv_obj_get_child(c, 0), &lv_image_class)) {
                    row = c;
                }
            }
            require_true(row != NULL, "full-screen chart has four digit images and a colon");
            {
                lv_area_t c0;
                lv_area_t c1;
                lv_obj_t *colon = lv_obj_get_child(row, 2);
                lv_obj_get_coords(colon, &c0);
                lv_image_set_src(lv_obj_get_child(row, 0), &ui_focus_digit_1);
                lv_image_set_src(lv_obj_get_child(row, 1), &ui_focus_digit_1);
                lv_obj_update_layout(lv_screen_active());
                lv_obj_get_coords(colon, &c1);
                require_true(c0.x1 == c1.x1, "full-screen colon stays put for narrow digits");
            }
        }
        require_true(deck_get_obj(fid, &fobj), "Focus timer is readable after idle");
        fobj.attr.focus.timer.phase = DECK_FOCUS_SHORT_BREAK;
        fobj.attr.focus.timer.run = true;
        fobj.attr.focus.timer.remain_s = 300;
        require_true(deck_ingest(fid, &fobj), "short break ingest succeeds");
        lv_tick_inc(210);
        pump();
        require_true(find_label(lv_screen_active(), "Leg 1 of 4 - bound for Lantern Isle") == NULL,
                     "full-screen chart is removed for a break");
    }

    ui_sm_post(EVENT_OPEN_FOCUS_SETTINGS);
    pump();
    settle_screen();
    require_true(ui_sm_state() == STATE_FOCUS_SETTINGS, "focus settings opens");
    {
        deck_obj_t focus_settings;
        lv_obj_t *duration = find_label(lv_screen_active(), "LONG HAUL");
        lv_obj_t *auto_label = find_label(lv_screen_active(), "Drop anchor automatically");
        require_true(duration != NULL && auto_label != NULL, "Focus setting controls are present");
        lv_obj_send_event(lv_obj_get_parent(duration), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(deck_find(DECK_TYPE_FOCUS), &focus_settings), "Focus settings are readable");
        require_true(focus_settings.attr.focus.settings.work_min == 45, "duration action updates backend");
        require_true(find_label(lv_screen_active(), "3h 30m") != NULL, "one-cycle total follows the leg length");
        lv_obj_send_event(lv_obj_get_parent(lv_obj_get_parent(auto_label)), LV_EVENT_SHORT_CLICKED, NULL);
        require_true(deck_get_obj(deck_find(DECK_TYPE_FOCUS), &focus_settings), "Focus settings remain readable");
        require_true(!focus_settings.attr.focus.settings.auto_start_breaks, "auto-break action updates backend");
    }
    marker = find_label(lv_screen_active(), "ONE CYCLE");
    require_true(marker != NULL, "settings content is present");
    assert_text_column_inside_row(lv_screen_active(), "ONE CYCLE");
    assert_text_column_inside_row(lv_screen_active(), "Drop anchor automatically");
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
