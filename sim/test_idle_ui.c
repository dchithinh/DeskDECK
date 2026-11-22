#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_priv.h"
#include "ui_sm.h"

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

static lv_obj_t *find_wash(lv_obj_t *obj)
{
    uint32_t i;

    if (lv_obj_get_width(obj) == 480 && lv_obj_get_height(obj) == 480 &&
            lv_obj_has_flag(obj, LV_OBJ_FLAG_IGNORE_LAYOUT)) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = find_wash(lv_obj_get_child(obj, i));
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static lv_obj_t *find_sized(lv_obj_t *obj, int32_t w, int32_t h)
{
    uint32_t i;

    if (lv_obj_get_class(obj) != &lv_image_class &&
            lv_obj_get_width(obj) == w && lv_obj_get_height(obj) == h) {
        return obj;
    }
    for (i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *found = find_sized(lv_obj_get_child(obj, i), w, h);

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
    require_true(lv_obj_get_style_pad_top(content, 0) == 24, "idle has 24px top inset");
    require_true(lv_obj_get_style_pad_bottom(content, 0) == 24, "idle has 24px bottom inset");
    require_true(find_label(content, "No city set") != NULL, "idle shows city placeholder");
    require_true(find_label(content, "Open Settings to set a city") != NULL,
                 "idle points at Settings to set a city");
    require_true(find_label(content, "--") != NULL, "idle uses weather placeholders");
    require_true(find_label(content, "Set city") == NULL, "idle has no set city");
    {
        lv_obj_t *wash = find_wash(content);

        require_true(wash != NULL, "idle has a full-panel glow widget");
        require_true(lv_obj_is_hidden(wash), "idle hides glow when no city is set");
    }
    {
        lv_obj_t *orb = find_sized(content, 78, 78);
        lv_obj_t *cloud_a = find_sized(content, 154, 102);
        lv_obj_t *cloud_b = find_sized(content, 122, 90);

        require_true(orb != NULL, "idle orb exists");
        require_true(cloud_a != NULL, "idle rear cloud exists");
        require_true(cloud_b != NULL, "idle front cloud exists");
        require_true(lv_obj_is_hidden(orb), "idle hides the sun when no city is set");
        require_true(lv_obj_is_hidden(cloud_a), "idle hides rear cloud when no city is set");
        require_true(lv_obj_is_hidden(cloud_b), "idle hides front cloud when no city is set");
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
    require_true(lv_obj_get_y(content) == 40, "weather content sits below status");
    require_true(lv_obj_get_height(content) == 440, "weather content is 440");
    require_true(lv_obj_get_style_pad_top(content, 0) == 8, "weather top pad restored");
    require_true(lv_obj_get_style_pad_bottom(content, 0) == 18, "weather bottom pad restored");
    require_true(find_label(content, "Set city") == NULL, "user weather has no Set city button");
    require_true(find_label(content, "Open Settings to set a city") != NULL,
                 "user weather points at Settings to set a city");
    {
        lv_obj_t *orb = find_sized(content, 78, 78);

        require_true(orb != NULL && lv_obj_is_hidden(orb),
                     "user weather hides the sun when no city is set");
    }

    ui_sm_post(EVENT_OPEN_HOME);
    pump();
    ui_sm_post(EVENT_OPEN_SETTINGS);
    pump();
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
