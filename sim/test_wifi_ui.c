#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_priv.h"
#include "ui_sm.h"
#include "ui_theme.h"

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

    for (i = 0; i < 8; i++) {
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

static lv_obj_t *find_class(lv_obj_t *obj, const lv_obj_class_t *cls)
{
    uint32_t i;

    if (is_hidden(obj)) {
        return NULL;
    }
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

static lv_obj_t *button_with_label(lv_obj_t *scope, const char *text)
{
    uint32_t i;
    lv_obj_t *found;

    if (is_hidden(scope)) {
        return NULL;
    }
    if (lv_obj_get_class(scope) == &lv_button_class &&
            find_label(scope, text) != NULL) {
        return scope;
    }
    for (i = 0; i < lv_obj_get_child_count(scope); i++) {
        found = button_with_label(lv_obj_get_child(scope, i), text);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

int main(void)
{
    lv_display_t *disp;
    lv_obj_t *desk;
    lv_obj_t *cafe;
    lv_obj_t *home;
    lv_obj_t *scan;
    lv_obj_t *forget;
    lv_obj_t *setup_name;
    lv_obj_t *setup_subtitle;
    lv_obj_t *setup_close;
    lv_obj_t *setup_icon;

    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");
    lv_init();
    disp = lv_display_create(TEST_HOR, TEST_VER);
    require_true(disp != NULL, "headless display is created");
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(disp, s_draw_buf, NULL, sizeof(s_draw_buf),
            LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, flush_cb);

    board_init();
    require_true(board_display_start(), "display backend starts");
    hw_init();
    deck_init();
    ui_init();
    pump();

    ui_sm_post(EVENT_OPEN_SETTINGS);
    pump();
    ui_sm_post(EVENT_OPEN_WIFI);
    pump();
    require_true(ui_sm_state() == STATE_WIFI, "Wi-Fi screen opens");
    require_true(find_class(lv_screen_active(), &lv_dropdown_class) == NULL,
            "scan list is not a dropdown");
    require_true(find_class(lv_screen_active(), &lv_textarea_class) == NULL,
            "password sheet is hidden until a secured unknown AP is tapped");

    scan = button_with_label(lv_screen_active(), "Scan");
    if (scan == NULL) {
        scan = button_with_label(lv_screen_active(), "Scanning...");
    }
    require_true(scan != NULL, "Scan control is present");
    lv_obj_send_event(scan, LV_EVENT_SHORT_CLICKED, NULL);
    pump();
    require_true(button_with_label(lv_screen_active(), "Scanning...") != NULL,
            "Scan shows Scanning... while a scan is in progress");

    desk = button_with_label(lv_screen_active(), "Desk Network");
    cafe = button_with_label(lv_screen_active(), "Cafe Open");
    home = button_with_label(lv_screen_active(), "Home 5G");
    require_true(desk != NULL, "Desk Network row");
    require_true(cafe != NULL, "Cafe Open row");
    require_true(home != NULL, "Home 5G row");
    lv_obj_add_state(desk, LV_STATE_PRESSED);
    require_true(lv_obj_get_style_transform_scale_x(desk, LV_PART_MAIN) == 241,
                 "AP row shrinks on press like the Figma mock");
    require_true(lv_obj_get_style_opa(desk, LV_PART_MAIN) == 220,
                 "AP row dims on press");
    lv_obj_remove_state(desk, LV_STATE_PRESSED);

    lv_obj_send_event(desk, LV_EVENT_LONG_PRESSED, NULL);
    pump();
    forget = button_with_label(lv_layer_top(), "Forget");
    require_true(forget != NULL, "long-press opens setup with Forget");
    setup_name = find_label(lv_layer_top(), "Desk Network");
    setup_subtitle = find_label(lv_layer_top(), "Network setup");
    setup_close = button_with_label(lv_layer_top(), "x");
    require_true(setup_name != NULL && setup_subtitle != NULL && setup_close != NULL,
            "setup popup shows name, subtitle, and close button");
    setup_icon = lv_obj_get_child(lv_obj_get_parent(setup_name), 1);
    require_true(setup_icon != NULL, "setup popup shows Wi-Fi icon");
    require_true(lv_obj_get_y(setup_subtitle) - lv_obj_get_y2(setup_name) >= 5,
            "setup subtitle has Figma spacing below network name");
    require_true(lv_obj_get_y(forget) - lv_obj_get_y2(setup_subtitle) >= 12,
            "Forget row is separated from setup subtitle");
    require_true(lv_obj_get_y(setup_close) < lv_obj_get_y(setup_name),
            "setup close button stays in the top-right header");
    require_true(lv_obj_get_y(setup_close) <= lv_obj_get_y(setup_icon) - 6,
            "setup close button sits above the Wi-Fi icon like Figma");
    require_true(find_label(lv_layer_top(), "Cancel") == NULL,
            "setup popup has no Cancel confirm");
    lv_obj_send_event(forget, LV_EVENT_SHORT_CLICKED, NULL);
    pump();
    require_true(find_label(lv_layer_top(), "Forget") == NULL,
            "Forget closes the setup popup immediately");

    home = button_with_label(lv_screen_active(), "Home 5G");
    require_true(home != NULL, "Home 5G row after Forget");
    lv_obj_send_event(home, LV_EVENT_SHORT_CLICKED, NULL);
    pump();
    require_true(find_class(lv_layer_top(), &lv_textarea_class) != NULL ||
                    find_class(lv_screen_active(), &lv_textarea_class) != NULL,
            "unknown secured AP opens the password sheet");
    require_true(find_label(lv_screen_active(), "Cancel") != NULL ||
                    find_label(lv_layer_top(), "Cancel") != NULL,
            "password sheet has Cancel");

    require_true(button_with_label(lv_screen_active(), "Cancel") != NULL, "Cancel");
    lv_obj_send_event(button_with_label(lv_screen_active(), "Cancel"),
            LV_EVENT_SHORT_CLICKED, NULL);
    pump();
    require_true(find_class(lv_screen_active(), &lv_textarea_class) == NULL,
            "Cancel closes the password sheet");

    cafe = button_with_label(lv_screen_active(), "Cafe Open");
    require_true(cafe != NULL, "Cafe Open row after sheet");
    lv_obj_send_event(cafe, LV_EVENT_SHORT_CLICKED, NULL);
    pump();
    require_true(find_class(lv_screen_active(), &lv_textarea_class) == NULL,
            "open AP does not open the password sheet");

    printf("Wi-Fi UI tests passed\n");
    return 0;
}
