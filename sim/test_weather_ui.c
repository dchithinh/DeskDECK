#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_weather_art.h"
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

/* The weather screen now plays an entry transition (fade + slide). Tests that read the
   resting layout neutralise it: clear the content root's transform back to its final state. */
static void settle(void)
{
    lv_obj_t *r = ui_content();

    if (r != NULL) {
        lv_anim_delete(r, NULL);
        lv_obj_set_style_translate_x(r, 0, 0);
        lv_obj_set_style_translate_y(r, 0, 0);
        lv_obj_set_style_transform_scale(r, 256, 0);
        lv_obj_set_style_opa(r, LV_OPA_COVER, 0);
        lv_obj_update_layout(lv_screen_active());
    }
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

static lv_obj_t *find_image(lv_obj_t *obj, const void *src)
{
    uint32_t i;

    if (obj == NULL) {
        return NULL;
    }
    if (lv_obj_get_class(obj) == &lv_image_class && lv_image_get_src(obj) == src) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = find_image(lv_obj_get_child(obj, i), src);

        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static lv_obj_t *button_holding_label(lv_obj_t *obj, const char *text)
{
    uint32_t i;

    if (is_hidden(obj)) {
        return NULL;
    }
    if (lv_obj_get_class(obj) == &lv_button_class && find_label(obj, text) != NULL) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = button_holding_label(lv_obj_get_child(obj, i), text);

        if (found != NULL) {
            return found;
        }
    }
    return NULL;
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

    /* The crew-deck home (the user's redesign) has no temperature chip; check the chip only
       on a home that still has one. */
    if (find_label(lv_screen_active(), "--") != NULL) {
        require_true(find_label(lv_screen_active(), "23°") == NULL, "home chip is not a fake 23°");
    }
    ui_sm_post(EVENT_OPEN_CREW);
    pump();
    require_true(find_label(ui_content(), "Weather") != NULL, "Weather is a crew poster");
    ui_sm_post(EVENT_OPEN_HOME);
    pump();

    wid = deck_create(DECK_TYPE_WEATHER, "Weather");
    require_true(wid != DECK_ID_NONE, "weather object exists");
    require_true(deck_weather_set_place(wid, "Ho Chi Minh City", 10.823f, 106.6297f),
                 "place is set");
    require_true(weather_apply_forecast_json(wid, k_forecast), "fixture snapshot applies");
    ui_sm_post(EVENT_TICK);
    pump();

    chip = find_label(lv_screen_active(), "+32°") != NULL ? button_with_label(lv_screen_active(), "+32°") : NULL;
    if (chip != NULL) {
        lv_obj_t *chip_ico = icon_beside_label(lv_screen_active(), "+32°");

        require_true(chip_ico != NULL, "home chip has a weather icon");
        require_true(lv_image_get_src(chip_ico) == &ui_ico_cloud,
                     "live chip uses cloud for partly cloudy, not sun");
        lv_obj_send_event(chip, LV_EVENT_SHORT_CLICKED, NULL);
    } else {
        ui_sm_post(EVENT_OPEN_WEATHER);
    }
    pump();

    require_true(ui_sm_state() == STATE_WEATHER, "weather opens");
    settle();  /* let the entry transition finish before reading the resting layout */
    require_true(find_label(ui_content(), "Ho Chi Minh City") != NULL, "city is on the weather screen");
    require_true(find_label(ui_content(), "+32°") != NULL, "current temp is on the weather screen");
    {
        /* figma Lookout layout: full screen, absolute positions */
        lv_obj_t *city = find_label(ui_content(), "Ho Chi Minh City");
        lv_area_t a;

        require_true(lv_obj_get_y(ui_content()) == 0 && lv_obj_get_height(ui_content()) == 480,
                     "weather is full screen like figma (no status bar)");
        lv_obj_get_coords(city, &a);
        require_true(a.x1 >= 20 && a.x1 <= 25 && a.y1 >= 74 && a.y1 <= 79, "city name (and its outline) at figma x 22, y 76");
        require_true(lv_obj_get_style_text_font(city, 0) == &ui_font_fredoka_24, "city name is Fredoka 24");
        require_true(find_label(ui_content(), "Weather") != NULL, "title ribbon reads Weather");
        require_true(find_label(ui_content(), "LOOKOUT") != NULL, "eyebrow tag reads LOOKOUT");
        require_true(find_image(ui_content(), &ui_wx_helm) != NULL, "ribbon carries the helm (settings)");
        require_true(find_image(ui_content(), &ui_ico_settings) == NULL, "no round settings button");
        require_true(find_image(ui_content(), &ui_ico_back) == NULL, "no round back button");
        require_true(ui_test_back_obj() != NULL, "weather registers a swipe-back target");
    }
    {
        /* big outlined temperature from glyph art: + 3 2 degree */
        lv_obj_t *plus = find_image(ui_content(), &ui_wx_temp_plus);
        lv_obj_t *deg = find_image(ui_content(), &ui_wx_temp_deg);

        require_true(plus != NULL && deg != NULL, "temperature is drawn with the outlined glyph art");
        require_true(lv_obj_get_parent(plus) == lv_obj_get_parent(find_image(ui_content(), &ui_wx_temp_3)),
                     "temperature glyphs share one tilted row");
        require_true(lv_obj_get_style_transform_rotation(lv_obj_get_parent(plus), 0) == -30,
                     "temperature row is tilted -3 degrees");
    }
    {
        /* partly cloudy day: sun and clouds, no rain, barometer needle at CHANGE */
        lv_obj_t *sun = find_image(ui_content(), &ui_wx_sun);
        lv_obj_t *needle = find_image(ui_content(), &ui_wx_baro_needle);
        lv_obj_t *ship = find_image(ui_content(), &ui_wx_ship);
        unsigned k;

        require_true(sun != NULL && !lv_obj_is_hidden(sun), "partly cloudy shows the sun");
        require_true(find_image(ui_content(), &ui_wx_cloud_a_day) != NULL, "day clouds are white");
        require_true(find_image(ui_content(), &ui_wx_rain_a) == NULL ||
                     lv_obj_is_hidden(find_image(ui_content(), &ui_wx_rain_a)), "no rain on a cloudy day");
        require_true(ship != NULL, "our ship rides the waves");
        require_true(needle != NULL && !lv_obj_is_hidden(needle), "live weather shows the barometer needle");
        for (k = 0; k < 20; k++) {
            lv_tick_inc(50);
            (void)lv_timer_handler();
        }
        require_true(lv_image_get_rotation(needle) == 0, "partly cloudy points the needle at CHANGE");
        require_true(lv_obj_get_x(find_image(ui_content(), &ui_wx_baro_face)) == 308,
                     "barometer at figma x 308");
    }
    require_true(find_label(ui_content(), "FRI") != NULL, "seven-day row includes Friday");
    {
        static const char *const names[] = {
            "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"
        };
        lv_obj_t *fri = find_image(lv_obj_get_parent(find_label(ui_content(), "FRI")), &ui_ico_cloud);
        lv_obj_t *mon_card = lv_obj_get_parent(find_label(ui_content(), "MON"));
        lv_obj_t *tue_card = lv_obj_get_parent(find_label(ui_content(), "TUE"));
        time_t now = time(NULL);
        struct tm *local = localtime(&now);
        static const char *const sun0[] = {
            "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"
        };
        lv_obj_t *today_card;
        uint32_t i;

        require_true(fri != NULL, "Friday uses the cloud icon");
        require_true(find_image(mon_card, &ui_ico_rain) != NULL, "Monday rain day uses the rain icon");
        require_true(find_image(tue_card, &ui_ico_storm) != NULL, "Tuesday storm day uses the storm icon");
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
        require_true(lv_obj_get_width(mon_card) == 57 && lv_obj_get_height(mon_card) == 112,
                     "forecast flags are 57 x 112 like figma");
        require_true(local != NULL && local->tm_wday >= 0 && local->tm_wday < 7, "local weekday is valid");
        today_card = lv_obj_get_parent(find_label(ui_content(), sun0[local->tm_wday]));
        require_true(find_image(today_card, &ui_wx_flag_today) != NULL, "today's flag is the yellow one");
        if (local->tm_wday != 1) {
            require_true(find_image(mon_card, &ui_wx_flag) != NULL, "Monday is parchment unless it is today");
        }
        /* tapping a flag shows that day in the hero */
        lv_obj_send_event(mon_card, LV_EVENT_SHORT_CLICKED, NULL);
        pump();
        require_true(find_label(ui_content(), "Monday - Rain") != NULL, "tapping Monday shows Monday's weather");
        require_true(find_image(ui_content(), &ui_wx_cloud_a_rain) != NULL, "a rainy day greys the clouds");
        lv_obj_send_event(today_card, LV_EVENT_SHORT_CLICKED, NULL);
        pump();
    }
    require_true(!labels_use_unsupported_glyphs(lv_screen_active()),
                 "weather screen has no middot or dash glyphs");
    {
        lv_obj_t *hum_lab = find_label(ui_content(), "70%");
        lv_obj_t *wind_lab = find_label(ui_content(), "12 km/h");
        lv_obj_t *feels_lab = find_label(ui_content(), "Feels 34°");

        require_true(hum_lab != NULL && wind_lab != NULL && feels_lab != NULL, "gauge chips show the stats");
        require_true(find_image(lv_obj_get_parent(hum_lab), &ui_ico_droplet) != NULL,
                     "humidity uses the droplet icon");
        require_true(find_image(lv_obj_get_parent(wind_lab), &ui_ico_wind) != NULL, "wind uses the wind icon");
        require_true(lv_obj_get_style_text_font(hum_lab, 0) == &ui_font_fredoka_13, "chips use Fredoka 13");
        require_true(lv_obj_get_width(lv_obj_get_parent(hum_lab)) == 150 &&
                     lv_obj_get_height(lv_obj_get_parent(hum_lab)) == 38, "gauge chips are 150 x 38");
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
        static const char k_storm_night[] =
            "{"
            "\"current\":{"
            "\"temperature_2m\":28.0,"
            "\"apparent_temperature\":30.0,"
            "\"relative_humidity_2m\":85,"
            "\"wind_speed_10m\":18.0,"
            "\"weather_code\":95,"
            "\"is_day\":0"
            "},"
            "\"daily\":{"
            "\"time\":[\"2026-11-20\",\"2026-11-21\",\"2026-11-22\","
            "\"2026-11-23\",\"2026-11-24\",\"2026-11-25\",\"2026-11-26\"],"
            "\"temperature_2m_max\":[32.0,31.0,30.0,29.0,28.0,27.0,26.0],"
            "\"temperature_2m_min\":[24.0,23.0,22.0,21.0,20.0,19.0,18.0],"
            "\"weather_code\":[95,95,61,80,95,0,1]"
            "}"
            "}";
        lv_obj_t *rain;
        lv_obj_t *needle;
        unsigned k;

        require_true(weather_apply_forecast_json(wid, k_rain), "rain snapshot applies");
        ui_sm_post(EVENT_TICK);
        pump();
        rain = find_image(ui_content(), &ui_wx_rain_a);
        require_true(rain != NULL && !lv_obj_is_hidden(rain), "rain draws falling streaks");
        require_true(lv_image_get_inner_align(rain) == LV_IMAGE_ALIGN_TILE, "rain streaks are a scrolling tile");
        require_true(lv_obj_is_hidden(find_image(ui_content(), &ui_wx_sun)), "rain hides the sun");
        {
            int32_t y0 = lv_image_get_offset_y(rain);

            for (k = 0; k < 4; k++) {
                lv_tick_inc(70);
                (void)lv_timer_handler();
            }
            require_true(lv_image_get_offset_y(rain) != y0, "rain falls (tile offset moves)");
        }
        require_true(weather_apply_forecast_json(wid, k_storm_night), "storm night snapshot applies");
        ui_sm_post(EVENT_TICK);
        pump();
        require_true(!lv_obj_is_hidden(find_image(ui_content(), &ui_wx_moon)), "night shows the moon");
        require_true(find_image(ui_content(), &ui_wx_cloud_a_night) != NULL, "night clouds are navy");
        needle = find_image(ui_content(), &ui_wx_baro_needle);
        for (k = 0; k < 20; k++) {
            lv_tick_inc(50);
            (void)lv_timer_handler();
        }
        require_true(lv_image_get_rotation(needle) == 3600 - 560, "storm points the needle at STORM (-56 deg)");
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
        settle();
        require_true(lv_obj_get_style_opa(ui_content(), 0) == LV_OPA_COVER,
                     "weather settles fully visible after its entry transition");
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

        require_true(find_label(ui_content(), "Next island") != NULL, "City title reads Next island");
        require_true(find_label(ui_content(), "CHART A COURSE TO") != NULL, "search label uses the sea words");
        {
            lv_obj_t *spy = button_with_label(ui_content(), "Spy");

            require_true(spy != NULL, "Spy button exists");
            require_true(!lv_obj_is_clickable(spy), "Spy waits for a city name");
            lv_textarea_set_text(field, "ho chi minh");
            pump();
            require_true(lv_obj_is_clickable(spy), "typing enables Spy");
            require_true(lv_color_eq(lv_obj_get_style_bg_color(spy, 0), ui_col(COL_V_CORAL)),
                         "Spy is coral when ready");
            {
                lv_area_t spy_area;
                lv_area_t kb_area;

                lv_obj_update_layout(lv_screen_active());
                lv_obj_update_layout(lv_layer_top());
                lv_obj_get_coords(spy, &spy_area);
                lv_obj_get_coords(kb, &kb_area);
                require_true(spy_area.y2 < kb_area.y1, "Spy sits above the keyboard overlay");
                require_true(kb_area.y2 == 479, "the keyboard sits at the bottom of the screen");
            }
            lv_obj_send_event(spy, LV_EVENT_SHORT_CLICKED, NULL);
        }
        pump();
        require_true(lv_obj_is_hidden(kb), "Search dismisses the keyboard so matches are tappable");
        require_true(button_holding_label(ui_content(), "Ho Chi Minh City") != NULL,
                     "Ho Chi Minh matches Ho Chi Minh City");
        require_true(find_label(ui_content(), "Hanoi") == NULL,
                     "unrelated cities are not listed");

        lv_obj_send_event(button_holding_label(ui_content(), "Ho Chi Minh City"),
                          LV_EVENT_SHORT_CLICKED, NULL);
        pump();
        require_true(ui_sm_state() == STATE_WEATHER, "picking a match opens weather");
        require_true(find_label(ui_content(), "Ho Chi Minh City") != NULL,
                     "picked city is on the weather screen");
    }

    {
        /* swipe back (figma: drag right from the left edge; commit past 150 px) */
        unsigned k;

        ui_sm_post(EVENT_OPEN_WEATHER_SETTINGS);
        pump();
        require_true(ui_test_back_depth() >= 1, "the screen we came from is kept for the swipe");
        require_true(ui_test_swipe_back(100), "City can be swiped");
        for (k = 0; k < 20; k++) {
            lv_tick_inc(20);
            (void)lv_timer_handler();
        }
        require_true(ui_sm_state() == STATE_WEATHER_SETTINGS, "a short swipe springs back");
        require_true(!lv_obj_is_hidden(ui_content()), "the real screen is back after a short swipe");
        require_true(ui_test_swipe_back(200), "City can be swiped again");
        for (k = 0; k < 20; k++) {
            lv_tick_inc(20);
            (void)lv_timer_handler();
        }
        require_true(ui_sm_state() == STATE_WEATHER, "swiping City goes back to Weather");
        require_true(lv_obj_get_style_opa(ui_content(), 0) == LV_OPA_COVER &&
                     lv_obj_get_style_translate_x(ui_content(), 0) == 0,
                     "the screen we swiped back to does not play its entry animation");
        require_true(ui_test_swipe_back(260), "Weather can be swiped");
        for (k = 0; k < 20; k++) {
            lv_tick_inc(20);
            (void)lv_timer_handler();
        }
        require_true(ui_sm_state() == STATE_HOME, "swiping Weather goes Home");
        require_true(!ui_test_swipe_back(260), "Home has nothing to swipe back to");
        require_true(ui_test_back_depth() == 0, "the back stack is empty at Home");

        /* a screen that animates in (Focus) skips that animation after a swipe back */
        ui_sm_post(EVENT_OPEN_FOCUS);
        pump();
        require_true(find_image(ui_content(), &ui_wx_helm) != NULL, "Focus ribbon carries the helm");
        ui_sm_post(EVENT_OPEN_FOCUS_SETTINGS);
        pump();
        require_true(find_image(ui_content(), &ui_wx_helm) == NULL, "Voyage plan has no settings helm");
        require_true(ui_test_swipe_back(200), "Voyage plan can be swiped");
        for (k = 0; k < 12; k++) {
            lv_tick_inc(20);
            (void)lv_timer_handler();
        }
        require_true(ui_sm_state() == STATE_FOCUS, "swiping Voyage plan goes back to Focus");
        require_true(lv_obj_get_style_opa(ui_content(), 0) == LV_OPA_COVER &&
                     lv_obj_get_style_translate_x(ui_content(), 0) == 0,
                     "Focus appears at once after the swipe (no fade-in)");
        ui_sm_post(EVENT_OPEN_HOME);
        pump();
    }

    printf("Weather UI tests passed\n");
    return 0;
}
