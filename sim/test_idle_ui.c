#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_weather_art.h"

#include "lvgl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_HOR 480
#define TEST_VER 480

static uint8_t s_draw_buf[TEST_HOR * TEST_VER * 4];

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

static lv_obj_t *find_image(lv_obj_t *obj, const void *src)
{
    uint32_t i;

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

int main(void)
{
    lv_display_t *disp;
    deck_id_t sid;
    lv_obj_t *content;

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

    sid = deck_find(DECK_TYPE_SETTINGS);
    require_true(sid != DECK_ID_NONE, "settings exist");

    ui_sm_post(EVENT_OPEN_IDLE_WEATHER);
    pump();
    require_true(ui_sm_state() == STATE_IDLE_WEATHER, "idle weather state");
    content = ui_content();
    require_true(lv_obj_get_y(content) == 0, "idle content starts at y 0");
    require_true(lv_obj_get_height(content) == 480, "idle content is full height");
    require_true(find_label(content, "No city set") != NULL, "idle shows city placeholder");
    require_true(find_label(content, "Open Settings to set a city") != NULL,
                 "idle points at Settings to set a city");
    require_true(find_label(content, "--") != NULL, "idle uses weather placeholders");
    require_true(find_label(content, "Set city") == NULL, "idle has no set city");
    {
        /* figma .weather-idle: no title bar, the hero moves up 41px (city name at y 35) */
        lv_obj_t *city = find_label(content, "No city set");
        lv_area_t a;

        lv_obj_get_coords(city, &a);
        require_true(a.y1 >= 33 && a.y1 <= 38, "idle city name sits at the figma y");
        require_true(find_label(content, "Weather") == NULL, "idle has no title ribbon");
        require_true(find_image(content, &ui_wx_ship) != NULL, "idle shows the ship on the sea");
        require_true(lv_obj_is_hidden(find_image(content, &ui_wx_sun)),
                     "idle hides the sun when no city is set");
        require_true(lv_obj_is_hidden(find_image(content, &ui_wx_baro_needle)),
                     "idle barometer has no needle without a forecast");
    }
    ui_sm_post(EVENT_OPEN_WEATHER_SETTINGS);
    pump();
    require_true(ui_sm_state() == STATE_IDLE_WEATHER, "settings event is ignored on idle");

    ui_sm_post(EVENT_IDLE_DISMISS);
    pump();
    ui_sm_post(EVENT_OPEN_WEATHER);
    pump();
    content = ui_content();
    require_true(ui_sm_state() == STATE_WEATHER, "user weather still opens");
    require_true(lv_obj_get_y(content) == 0, "weather is full screen (figma: no status bar)");
    require_true(lv_obj_get_height(content) == 480, "weather content is 480");
    require_true(find_label(content, "Set city") == NULL, "user weather has no Set city button");
    require_true(find_label(content, "Open Settings to set a city") != NULL,
                 "user weather points at Settings to set a city");
    require_true(find_label(content, "Weather") != NULL, "user weather has the title ribbon");
    require_true(lv_obj_is_hidden(find_image(content, &ui_wx_sun)),
                 "user weather hides the sun when no city is set");

    ui_sm_post(EVENT_OPEN_HOME);
    pump();
    ui_sm_post(EVENT_OPEN_SETTINGS);
    pump();
    content = ui_content();
    require_true(lv_obj_get_y(content) == 40, "dark screens sit below the status bar again");
    require_true(lv_obj_get_style_pad_top(content, 0) == 8, "top pad restored after weather");
    require_true(lv_obj_get_style_pad_left(content, 0) == 22, "side pad restored after weather");
    ui_sm_post(EVENT_OPEN_SLEEP);
    pump();
    require_true(find_label(ui_content(), "Idle timeout") != NULL, "sleep screen has idle row");
    require_true(find_label(ui_content(), "Never") != NULL, "idle default is Never");

    ui_sm_post(EVENT_OPEN_IDLE_TIMEOUT);
    pump();
    require_true(find_label(ui_content(), "Idle timeout") != NULL, "idle picker title");
    require_true(find_label(ui_content(), "Do not show idle weather") != NULL,
                 "idle never description");

    printf("Idle UI tests passed\n");
    return 0;
}
