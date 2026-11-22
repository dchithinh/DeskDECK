#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_fonts.h"
#include "ui_theme.h"
#include "weather/weather.h"

#include "lvgl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TEST_HOR 480
#define TEST_VER 480

static uint8_t s_draw_buf[TEST_HOR * TEST_VER * 4];

static const char k_forecast[] =
    "{"
    "\"current\":{"
    "\"temperature_2m\":32.4,"
    "\"apparent_temperature\":34.1,"
    "\"relative_humidity_2m\":70,"
    "\"wind_speed_10m\":12.3,"
    "\"weather_code\":2"
    "},"
    "\"daily\":{"
    "\"time\":[\"2026-11-20\",\"2026-11-21\",\"2026-11-22\","
    "\"2026-11-23\",\"2026-11-24\",\"2026-11-25\",\"2026-11-26\"],"
    "\"temperature_2m_max\":[32.0,31.0,30.0,29.0,28.0,27.0,26.0],"
    "\"temperature_2m_min\":[24.0,23.0,22.0,21.0,20.0,19.0,18.0],"
    "\"weather_code\":[2,3,61,80,95,0,1]"
    "}"
    "}";

static void require_true(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "[FAIL] %s\n", message);
        exit(1);
    }
}

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    (void)area;
    (void)px_map;
    lv_display_flush_ready(disp);
}

static void pump(void)
{
    unsigned i;

    for (i = 0; i < 12; i++) {
        (void)lv_timer_handler();
    }
    lv_obj_update_layout(lv_screen_active());
    lv_obj_update_layout(lv_layer_top());
}

static bool is_hidden(const lv_obj_t *obj)
{
    while (obj != NULL) {
        if (lv_obj_is_hidden(obj)) {
            return true;
        }
        obj = lv_obj_get_parent(obj);
    }
    return false;
}

static lv_obj_t *find_label(lv_obj_t *obj, const char *text)
{
    uint32_t i;

    if (is_hidden(obj)) {
        return NULL;
    }
    if (lv_obj_get_class(obj) == &lv_label_class &&
            strcmp(lv_label_get_text(obj), text) == 0) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = find_label(lv_obj_get_child(obj, i), text);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static lv_obj_t *icon_beside_label(lv_obj_t *scope, const char *text)
{
    lv_obj_t *label = find_label(scope, text);
    lv_obj_t *row;
    uint32_t i;

    require_true(label != NULL, text);
    row = lv_obj_get_parent(label);
    require_true(row != NULL, "stat label has a row");
    for (i = 0; i < lv_obj_get_child_count(row); i++) {
        lv_obj_t *child = lv_obj_get_child(row, i);
        if (lv_obj_get_class(child) == &lv_image_class) {
            return child;
        }
    }
    return NULL;
}

static const lv_image_dsc_t *find_orb_dsc(lv_obj_t *obj)
{
    uint32_t i;

    if (lv_obj_get_class(obj) == &lv_image_class) {
        const lv_image_dsc_t *dsc = lv_image_get_src(obj);

        if (dsc != NULL && dsc->header.w == 78 && dsc->header.h == 78 &&
                dsc->header.cf == LV_COLOR_FORMAT_ARGB8888 && dsc->data != NULL) {
            return dsc;
        }
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        const lv_image_dsc_t *found = find_orb_dsc(lv_obj_get_child(obj, i));

        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static void count_orb_opaque(const lv_image_dsc_t *dsc, int *opaque, int *left, int *right)
{
    int32_t x;
    int32_t y;

    *opaque = 0;
    *left = 0;
    *right = 0;
    for (y = 0; y < 78; y++) {
        for (x = 0; x < 78; x++) {
            const uint8_t *p = dsc->data + ((size_t)((y * 78) + x) * 4u);

            if (p[3] < 128) {
                continue;
            }
            (*opaque)++;
            if (x < 39) {
                (*left)++;
            } else {
                (*right)++;
            }
        }
    }
}

static lv_obj_t *find_sized(lv_obj_t *obj, int32_t w, int32_t h, bool skip_image)
{
    uint32_t i;

    if ((!skip_image || lv_obj_get_class(obj) != &lv_image_class) &&
            lv_obj_get_width(obj) == w && lv_obj_get_height(obj) == h) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = find_sized(lv_obj_get_child(obj, i), w, h, skip_image);

        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static int count_sized(lv_obj_t *obj, int32_t w, int32_t h)
{
    uint32_t i;
    int n = 0;

    if (lv_obj_is_hidden(obj)) {
        return 0;
    }
    if (lv_obj_get_class(obj) != &lv_image_class &&
            lv_obj_get_width(obj) == w && lv_obj_get_height(obj) == h) {
        n = 1;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        n += count_sized(lv_obj_get_child(obj, i), w, h);
    }
    return n;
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

static bool labels_use_unsupported_glyphs(lv_obj_t *obj)
{
    uint32_t i;
    const char *text;

    if (lv_obj_get_class(obj) == &lv_label_class) {
        text = lv_label_get_text(obj);
        if (text != NULL && (strstr(text, "\xC2\xB7") != NULL ||
                             strstr(text, "\xE2\x80\x94") != NULL ||
                             strstr(text, "\xE2\x80\x93") != NULL)) {
            return true;
        }
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        if (labels_use_unsupported_glyphs(lv_obj_get_child(obj, i))) {
            return true;
        }
    }
    return false;
}

static lv_obj_t *button_with_label(lv_obj_t *scope, const char *text)
{
    lv_obj_t *label = find_label(scope, text);
    lv_obj_t *cur;

    require_true(label != NULL, text);
    cur = label;
    while (cur != NULL) {
        if (lv_obj_get_class(cur) == &lv_button_class) {
            return cur;
        }
        cur = lv_obj_get_parent(cur);
    }
    return NULL;
}

int main(void)
{
    lv_display_t *disp;
    lv_obj_t *chip;
    deck_id_t wid;

    lv_init();
    disp = lv_display_create(TEST_HOR, TEST_VER);
    require_true(disp != NULL, "headless display is created");
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(disp, s_draw_buf, NULL, sizeof(s_draw_buf),
                           LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, flush_cb);

    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");
    require_true(board_init(), "board init");
    require_true(board_display_start(), "display starts");
    require_true(hw_init(), "hw init");
    deck_init();
    ui_init();
    pump();

    require_true(find_label(lv_screen_active(), "--") != NULL, "home chip shows -- until live");
    require_true(find_label(lv_screen_active(), "23°") == NULL, "home chip is not a fake 23°");
    require_true(find_label(ui_content(), "Weather") != NULL, "weather is a default home tile");

    ui_sm_post(EVENT_OPEN_ADD);
    pump();
    require_true(find_label(ui_content(), "View current conditions") == NULL,
                 "weather is not in the add list");
    ui_sm_post(EVENT_OPEN_HOME);
    pump();

    wid = deck_create(DECK_TYPE_WEATHER, "Weather");
    require_true(wid != DECK_ID_NONE, "weather object exists");
    require_true(deck_weather_set_place(wid, "Ho Chi Minh City", 10.823f, 106.6297f),
                 "place is set");
    require_true(weather_apply_forecast_json(wid, k_forecast), "fixture snapshot applies");
    ui_sm_post(EVENT_TICK);
    pump();

    require_true(find_label(lv_screen_active(), "+32°") != NULL, "live chip shows +32°");
    chip = button_with_label(lv_screen_active(), "+32°");
    require_true(chip != NULL, "chip is tappable");
    {
        lv_obj_t *chip_ico = icon_beside_label(lv_screen_active(), "+32°");

        require_true(chip_ico != NULL, "home chip has a weather icon");
        require_true(lv_image_get_src(chip_ico) == &ui_ico_cloud,
                     "live chip uses cloud for partly cloudy, not sun");
    }
    lv_obj_send_event(chip, LV_EVENT_SHORT_CLICKED, NULL);
    pump();

    require_true(ui_sm_state() == STATE_WEATHER, "chip tap opens weather");
    require_true(find_label(ui_content(), "Ho Chi Minh City") != NULL, "city is on the weather screen");
    require_true(find_label(ui_content(), "+32°") != NULL, "current temp is on the weather screen");
    {
        lv_obj_t *city = find_label(ui_content(), "Ho Chi Minh City");
        lv_obj_t *head = lv_obj_get_parent(lv_obj_get_parent(city));

        require_true(lv_obj_get_style_pad_top(head, 0) == 12,
                     "city and temp sit 12px lower");
    }
    {
        lv_obj_t *orb = find_sized(ui_content(), 78, 78, true);
        lv_obj_t *cloud_a = find_sized(ui_content(), 154, 102, true);
        lv_obj_t *cloud_b = find_sized(ui_content(), 122, 90, true);

        require_true(orb != NULL, "weather orb exists");
        require_true(cloud_a != NULL, "rear cloud exists");
        require_true(cloud_b != NULL, "front cloud exists");
        require_true(lv_obj_get_y(orb) == 2, "sun and moon sit 8px higher");
        require_true(lv_obj_get_y(cloud_a) == 44, "rear cloud sits 8px higher");
        require_true(lv_obj_get_y(cloud_b) == 68, "front cloud sits 8px higher");
    }
    require_true(find_label(ui_content(), "FRI") != NULL, "seven-day row includes Friday");
    {
        static const char *const names[] = {
            "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"
        };
        lv_obj_t *fri = icon_beside_label(ui_content(), "FRI");
        lv_obj_t *mon = icon_beside_label(ui_content(), "MON");
        lv_obj_t *tue = icon_beside_label(ui_content(), "TUE");
        lv_obj_t *mon_lab = find_label(ui_content(), "MON");
        lv_obj_t *mon_card;
        time_t now = time(NULL);
        struct tm *local = localtime(&now);
        static const char *const sun0[] = {
            "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"
        };
        const char *today;
        lv_obj_t *today_lab;
        lv_obj_t *today_card;
        uint32_t i;

        require_true(fri != NULL && mon != NULL && tue != NULL, "day cards have icons");
        require_true(lv_image_get_src(fri) == &ui_ico_cloud,
                     "Friday uses the cloud icon");
        require_true(lv_image_get_src(mon) == &ui_ico_rain,
                     "Monday rain day uses the rain icon");
        require_true(lv_image_get_src(tue) == &ui_ico_storm,
                     "Tuesday storm day uses the storm icon");
        require_true(mon_lab != NULL, "Monday label exists");
        mon_card = lv_obj_get_parent(mon_lab);
        require_true(find_label(mon_card, "+29°") != NULL,
                     "Monday column uses Monday's forecast high, not today's leftmost high");
        for (i = 1; i < 7; i++) {
            lv_area_t a;
            lv_area_t b;
            lv_obj_t *left = find_label(ui_content(), names[i - 1]);
            lv_obj_t *right = find_label(ui_content(), names[i]);

            require_true(left != NULL && right != NULL, names[i]);
            lv_obj_get_coords(left, &a);
            lv_obj_get_coords(right, &b);
            require_true(a.x1 < b.x1, "week strip is Monday through Sunday, left to right");
        }
        require_true(local != NULL && local->tm_wday >= 0 && local->tm_wday < 7,
                     "local weekday is valid");
        today = sun0[local->tm_wday];
        today_lab = find_label(ui_content(), today);
        require_true(today_lab != NULL, "today's weekday is in the strip");
        today_card = lv_obj_get_parent(today_lab);
        require_true(lv_color_eq(lv_obj_get_style_border_color(today_card, 0), ui_col(COL_LIME)),
                     "today's weekday is highlighted");
        if (local->tm_wday != 1) {
            require_true(!lv_color_eq(lv_obj_get_style_border_color(mon_card, 0),
                                      ui_col(COL_LIME)),
                         "Monday is not highlighted unless it is today");
        }
    }
    require_true(find_label(ui_content(), "Friday - Partly cloudy") != NULL,
                 "weekday uses ASCII hyphen, not middot");
    require_true(!labels_use_unsupported_glyphs(lv_screen_active()),
                 "weather screen has no middot or dash glyphs");
    {
        lv_obj_t *hum_lab = find_label(ui_content(), "70%");
        lv_obj_t *wind_lab = find_label(ui_content(), "12 km/h");
        lv_obj_t *feels_lab = find_label(ui_content(), "Feels 34°");
        lv_obj_t *hum = icon_beside_label(ui_content(), "70%");
        lv_obj_t *wind = icon_beside_label(ui_content(), "12 km/h");
        lv_obj_t *feels = icon_beside_label(ui_content(), "Feels 34°");

        require_true(hum != NULL, "humidity has an icon");
        require_true(wind != NULL, "wind has an icon");
        require_true(feels != NULL, "feels has an icon");
        require_true(lv_image_get_src(hum) == &ui_ico_droplet,
                     "humidity uses the droplet icon");
        require_true(lv_image_get_src(wind) == &ui_ico_wind,
                     "wind uses the wind icon");
        require_true(lv_obj_get_style_text_font(hum_lab, 0) == &ui_font_dm_18,
                     "humidity uses 18px type");
        require_true(lv_obj_get_style_text_font(wind_lab, 0) == &ui_font_dm_18,
                     "wind uses 18px type");
        require_true(lv_obj_get_style_text_font(feels_lab, 0) == &ui_font_dm_18,
                     "feels uses 18px type");
        require_true(lv_obj_get_width(hum) == 18, "humidity icon is 18px");
        require_true(lv_obj_get_width(wind) == 18, "wind icon is 18px");
        require_true(lv_obj_get_width(feels) == 18, "feels icon is 18px");
        require_true(lv_obj_get_width(lv_obj_get_parent(lv_obj_get_parent(hum_lab))) == 150,
                     "stats column is 150px");
    }
    {
        const lv_image_dsc_t *orb = find_orb_dsc(ui_content());
        int day_n;
        int day_l;
        int day_r;
        int night_n;
        int night_l;
        int night_r;
        static const char k_night[] =
            "{"
            "\"current\":{"
            "\"temperature_2m\":27.0,"
            "\"apparent_temperature\":28.0,"
            "\"relative_humidity_2m\":70,"
            "\"wind_speed_10m\":8.0,"
            "\"weather_code\":0,"
            "\"is_day\":0"
            "},"
            "\"daily\":{"
            "\"time\":[\"2026-11-20\",\"2026-11-21\",\"2026-11-22\","
            "\"2026-11-23\",\"2026-11-24\",\"2026-11-25\",\"2026-11-26\"],"
            "\"temperature_2m_max\":[32.0,31.0,30.0,29.0,28.0,27.0,26.0],"
            "\"temperature_2m_min\":[24.0,23.0,22.0,21.0,20.0,19.0,18.0],"
            "\"weather_code\":[0,3,61,80,95,0,1]"
            "}"
            "}";

        require_true(orb != NULL, "day weather draws a 78px orb");
        count_orb_opaque(orb, &day_n, &day_l, &day_r);
        require_true(day_n > 3500, "day orb is a full disk");
        require_true(weather_apply_forecast_json(wid, k_night), "night snapshot applies");
        ui_sm_post(EVENT_TICK);
        pump();
        orb = find_orb_dsc(ui_content());
        require_true(orb != NULL, "night weather still draws a 78px orb");
        count_orb_opaque(orb, &night_n, &night_l, &night_r);
        require_true(night_n > 1200 && night_n < day_n * 3 / 4,
                     "night orb is a near-half crescent");
        require_true(night_l > night_r, "crescent opening matches Figma (lit mass on the left)");
        {
            int32_t x;
            int32_t y;
            int cream = 0;

            for (y = 0; y < 78; y++) {
                for (x = 0; x < 78; x++) {
                    const uint8_t *p = orb->data + ((size_t)((y * 78) + x) * 4u);

                    if (p[3] < 200) {
                        continue;
                    }
                    if (p[2] > p[0] && p[2] > 180 && p[0] < 210) {
                        cream++;
                    }
                }
            }
            require_true(cream > 200, "night orb uses cream moon fill, not lime");
        }
        {
            int32_t x;
            int32_t y;
            int fringe = 0;

            for (y = 0; y < 78; y++) {
                for (x = 0; x < 78; x++) {
                    const uint8_t *p = orb->data + ((size_t)((y * 78) + x) * 4u);

                    if (p[3] > 16 && p[3] < 240) {
                        fringe++;
                    }
                }
            }
            require_true(fringe > 80, "moon rim uses partial alpha, not a stair-step edge");
        }
        require_true(weather_apply_forecast_json(wid, k_forecast), "day snapshot restored");
        ui_sm_post(EVENT_TICK);
        pump();
    }
    {
        static const char k_rain[] =
            "{"
            "\"current\":{"
            "\"temperature_2m\":30.0,"
            "\"apparent_temperature\":32.0,"
            "\"relative_humidity_2m\":80,"
            "\"wind_speed_10m\":10.0,"
            "\"weather_code\":61,"
            "\"is_day\":1"
            "},"
            "\"daily\":{"
            "\"time\":[\"2026-11-20\",\"2026-11-21\",\"2026-11-22\","
            "\"2026-11-23\",\"2026-11-24\",\"2026-11-25\",\"2026-11-26\"],"
            "\"temperature_2m_max\":[32.0,31.0,30.0,29.0,28.0,27.0,26.0],"
            "\"temperature_2m_min\":[24.0,23.0,22.0,21.0,20.0,19.0,18.0],"
            "\"weather_code\":[61,61,61,80,95,0,1]"
            "}"
            "}";
        static const char k_storm[] =
            "{"
            "\"current\":{"
            "\"temperature_2m\":28.0,"
            "\"apparent_temperature\":30.0,"
            "\"relative_humidity_2m\":85,"
            "\"wind_speed_10m\":18.0,"
            "\"weather_code\":95,"
            "\"is_day\":1"
            "},"
            "\"daily\":{"
            "\"time\":[\"2026-11-20\",\"2026-11-21\",\"2026-11-22\","
            "\"2026-11-23\",\"2026-11-24\",\"2026-11-25\",\"2026-11-26\"],"
            "\"temperature_2m_max\":[32.0,31.0,30.0,29.0,28.0,27.0,26.0],"
            "\"temperature_2m_min\":[24.0,23.0,22.0,21.0,20.0,19.0,18.0],"
            "\"weather_code\":[95,95,61,80,95,0,1]"
            "}"
            "}";
        lv_obj_t *orb;
        lv_obj_t *bolt;

        require_true(weather_apply_forecast_json(wid, k_rain), "rain snapshot applies");
        ui_sm_post(EVENT_TICK);
        pump();
        orb = find_sized(ui_content(), 78, 78, true);
        require_true(orb != NULL && lv_obj_is_hidden(orb), "day rain hides the sun");
        require_true(count_sized(ui_content(), 8, 8) >= 3, "rain draws three teardrops");
        bolt = find_sized(ui_content(), 22, 38, false);
        require_true(bolt == NULL || lv_obj_is_hidden(bolt), "rain has no lightning");
        require_true(weather_apply_forecast_json(wid, k_storm), "storm snapshot applies");
        ui_sm_post(EVENT_TICK);
        pump();
        orb = find_sized(ui_content(), 78, 78, true);
        require_true(orb != NULL && lv_obj_is_hidden(orb), "day storm hides the sun");
        require_true(count_sized(ui_content(), 8, 8) >= 3, "storm keeps raindrops");
        bolt = find_sized(ui_content(), 22, 38, false);
        require_true(bolt != NULL && !lv_obj_is_hidden(bolt), "storm shows lightning");
        require_true(weather_apply_forecast_json(wid, k_forecast), "day snapshot restored after rain");
        ui_sm_post(EVENT_TICK);
        pump();
    }

    ui_sm_post(EVENT_OPEN_HOME);
    pump();
    {
        uint32_t req = weather_forecast_request_seq();

        ui_sm_post(EVENT_OPEN_WEATHER);
        pump();
        require_true(ui_sm_state() == STATE_WEATHER, "weather tile reopens weather");
        require_true(find_label(ui_content(), "+32°") != NULL,
                     "reopening weather shows the live snapshot without waiting on a fetch");
        require_true(lv_obj_get_style_opa(ui_content(), 0) == LV_OPA_COVER,
                     "live weather opens fully visible, not faded in");
        require_true(weather_forecast_request_seq() == req,
                     "reopening live weather does not queue another fetch");
    }

    deck_weather_invalidate(wid);
    ui_sm_post(EVENT_OPEN_HOME);
    pump();
    ui_sm_post(EVENT_OPEN_WEATHER);
    pump();
    require_true(weather_forecast_pending(),
                 "reopening weather with a city but no snapshot queues a fetch");

    ui_sm_post(EVENT_OPEN_WEATHER_SETTINGS);
    pump();
    require_true(ui_sm_state() == STATE_WEATHER_SETTINGS, "weather settings open");
    {
        lv_obj_t *field = find_class(ui_content(), &lv_textarea_class);
        lv_obj_t *kb = find_class(lv_layer_top(), &lv_keyboard_class);

        if (kb == NULL) {
            kb = find_class(lv_screen_active(), &lv_keyboard_class);
        }
        require_true(field != NULL, "city field is present");
        require_true(kb != NULL, "city keyboard exists");
        require_true(lv_obj_is_hidden(kb), "city keyboard starts hidden until the field is focused");
        lv_obj_send_event(field, LV_EVENT_FOCUSED, NULL);
        pump();
        require_true(!lv_obj_is_hidden(kb), "city keyboard is visible for typing");
        require_true(!is_hidden(field), "city field stays visible while the keyboard is open");
        {
            lv_area_t field_area;
            lv_area_t kb_area;

            lv_obj_get_coords(field, &field_area);
            lv_obj_get_coords(kb, &kb_area);
            require_true(field_area.y2 < kb_area.y1, "city field sits above the keyboard overlay");
        }

        lv_textarea_set_text(field, "ho chi minh");
        {
            lv_obj_t *search = button_with_label(ui_content(), "Search");
            lv_area_t search_area;
            lv_area_t kb_area;

            require_true(search != NULL, "Search button exists");
            lv_obj_add_state(search, LV_STATE_PRESSED);
            require_true(lv_obj_get_style_transform_scale_x(search, LV_PART_MAIN) == 246,
                         "Search shrinks slightly on press");
            require_true(lv_color_eq(lv_obj_get_style_bg_color(search, 0),
                                    lv_color_hex(0xC4E55C)),
                         "Search uses the darker lime press fill");
            require_true(lv_obj_get_style_opa(search, 0) == LV_OPA_COVER,
                         "Search stays fully opaque on press");
            lv_obj_remove_state(search, LV_STATE_PRESSED);
            lv_obj_update_layout(lv_screen_active());
            lv_obj_update_layout(lv_layer_top());
            lv_obj_get_coords(search, &search_area);
            lv_obj_get_coords(kb, &kb_area);
            require_true(search_area.y2 < kb_area.y1,
                         "Search sits above the keyboard overlay");
            lv_obj_send_event(search, LV_EVENT_SHORT_CLICKED, NULL);
        }
        pump();
        require_true(lv_obj_is_hidden(kb), "Search dismisses the keyboard so matches are tappable");
        require_true(button_with_label(ui_content(), "Ho Chi Minh City") != NULL,
                     "Ho Chi Minh matches Ho Chi Minh City");
        require_true(find_label(ui_content(), "Hanoi") == NULL,
                     "unrelated cities are not listed");

        lv_obj_send_event(button_with_label(ui_content(), "Ho Chi Minh City"),
                          LV_EVENT_SHORT_CLICKED, NULL);
        pump();
        require_true(ui_sm_state() == STATE_WEATHER, "picking a match opens weather");
        require_true(find_label(ui_content(), "Ho Chi Minh City") != NULL,
                     "picked city is on the weather screen");
    }

    printf("Weather UI tests passed\n");
    return 0;
}
