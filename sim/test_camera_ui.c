#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "scr_camera.h"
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
}

static void settle_layout(void)
{
    unsigned i;

    for (i = 0; i < 4; i++) {
        (void)lv_timer_handler();
        lv_obj_update_layout(lv_screen_active());
        lv_obj_update_layout(lv_layer_top());
    }
}

static lv_obj_t *find_label(lv_obj_t *obj, const char *text)
{
    uint32_t i;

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

static lv_obj_t *object_with_label(lv_obj_t *scope, const char *text)
{
    lv_obj_t *label = find_label(scope, text);

    return label != NULL ? lv_obj_get_parent(label) : NULL;
}

int main(void)
{
    lv_display_t *disp;
    lv_obj_t *test;
    lv_obj_t *save;
    lv_obj_t *field;
    lv_obj_t *kb;
    lv_area_t test_area;
    lv_area_t save_area;
    lv_area_t feedback_area;
    lv_area_t row_area;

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

    scr_camera_begin_add();
    ui_sm_post(EVENT_OPEN_CAMERA_SETUP);
    pump();
    require_true(ui_sm_state() == STATE_CAMERA_SETUP, "camera setup opens");
    test = button_with_label(lv_screen_active(), "Test connection");
    save = button_with_label(lv_screen_active(), "Save camera");
    require_true(test != NULL, "Test connection is a button");
    require_true(save != NULL, "Save camera is a button");
    lv_obj_get_coords(test, &test_area);
    lv_obj_get_coords(save, &save_area);
    require_true(lv_obj_get_parent(test) == lv_obj_get_parent(save),
            "Test and Save share one action row");
    require_true(test_area.x2 <= save_area.x1,
            "Test sits to the left of Save");
    require_true(test_area.y1 == save_area.y1,
            "Test and Save share one row");
    require_true(lv_color_eq(lv_obj_get_style_bg_color(save, 0), ui_col(COL_LIME)),
            "Save camera uses the lime primary fill");
    require_true(!lv_color_eq(lv_obj_get_style_bg_color(test, 0), ui_col(COL_LIME)),
            "Test connection is not the lime primary fill");
    require_true(lv_obj_get_style_border_width(test, 0) >= 1,
            "Test connection uses the outline treatment");

    require_true(find_label(ui_content(), "Add camera") != NULL, "setup title is present");
    lv_obj_get_coords(lv_obj_get_parent(test), &row_area);
    {
        lv_obj_t *err = lv_obj_get_child(ui_content(),
                lv_obj_get_index(lv_obj_get_parent(test)) - 1);
        require_true(err != NULL, "test feedback sits above the action row");
        lv_obj_get_coords(err, &feedback_area);
        require_true(feedback_area.y2 <= row_area.y1,
                "test feedback is above Test/Save");
    }

    field = find_class(ui_content(), &lv_textarea_class);
    kb = find_class(lv_layer_top(), &lv_keyboard_class);
    if (kb == NULL) {
        kb = find_class(ui_content(), &lv_keyboard_class);
    }
    require_true(field != NULL, "a camera field is present");
    require_true(kb != NULL, "camera keyboard exists");
    require_true(lv_obj_get_height(field) == 43,
            "camera field height matches Figma");
    require_true(lv_obj_get_style_radius(field, 0) == 14,
            "camera field uses the Figma 14px radius");
    require_true(lv_color_eq(lv_obj_get_style_bg_color(field, 0), ui_col(COL_CARD)),
            "camera field uses the DeskDECK card fill");
    require_true(lv_obj_get_style_border_width(field, 0) >= 1,
            "camera field uses the Figma outline");
    require_true(lv_color_eq(lv_obj_get_style_border_color(field, 0), ui_col(COL_LINE)),
            "camera field starts with the idle outline");
    require_true(lv_obj_get_style_border_width(field, LV_PART_CURSOR) == 0,
            "unfocused camera field draws no caret");
    lv_obj_add_state(field, LV_STATE_FOCUSED);
    require_true(lv_obj_get_style_border_width(field, LV_PART_CURSOR) >= 2,
            "focused camera field draws a thick caret");
    require_true(lv_color_eq(lv_obj_get_style_border_color(field, LV_PART_CURSOR),
                    ui_col(COL_INK)),
            "camera field caret contrasts with the field fill");
    lv_obj_remove_state(field, LV_STATE_FOCUSED);
    {
        lv_obj_t *group = lv_obj_get_parent(field);
        lv_obj_t *label = lv_obj_get_child(group, 0);
        lv_obj_t *list = lv_obj_get_parent(group);
        lv_area_t label_area;
        lv_area_t field_area;

        require_true(lv_obj_get_child(group, 1) == field,
                "camera field label and box share one group");
        lv_obj_get_coords(label, &label_area);
        lv_obj_get_coords(field, &field_area);
        require_true(field_area.y1 - label_area.y2 >= 5,
                "camera field label clears the text box");
        require_true(lv_obj_get_style_pad_row(list, 0) >= 9,
                "camera field groups keep breathing room");
    }
    {
        lv_area_t content_area;

        lv_obj_get_coords(ui_content(), &content_area);
        require_true(save_area.y2 + 24 >= content_area.y2,
                "Test/Save sit near the bottom of the setup screen");
    }
    require_true(lv_obj_is_hidden(kb), "keyboard starts hidden");
    lv_obj_send_event(field, LV_EVENT_FOCUSED, NULL);
    pump();
    lv_obj_update_layout(lv_layer_top());
    require_true(!lv_obj_is_hidden(kb), "field focus shows the keyboard");
    require_true(lv_color_eq(lv_obj_get_style_border_color(field, 0), ui_col(COL_LIME)),
            "focused camera field uses the Figma lime outline");
    {
        lv_area_t kb_area;

        lv_obj_get_coords(kb, &kb_area);
        require_true(kb_area.y1 >= 0 && kb_area.y2 <= TEST_VER,
                "keyboard is drawn on the visible screen");
        require_true(lv_obj_get_height(kb) == 200,
                "keyboard height matches the Wi-Fi password keyboard");
        require_true(lv_color_eq(lv_obj_get_style_bg_color(kb, 0), ui_col(COL_BG)),
                "keyboard uses the DeskDECK background");
        require_true(lv_color_eq(lv_obj_get_style_bg_color(kb, LV_PART_ITEMS),
                        ui_col(COL_CARD)),
                "keys use the DeskDECK card fill");
        require_true(lv_color_eq(lv_obj_get_style_text_color(kb,
                        LV_PART_ITEMS | LV_STATE_CHECKED),
                        ui_col(COL_LIME)),
                "special keys use the DeskDECK lime ink");
    }
    require_true(!lv_obj_is_hidden(lv_obj_get_parent(test)),
            "Test/Save stay visible while the Wi-Fi keyboard is open");
    lv_obj_send_event(kb, LV_EVENT_READY, NULL);
    pump();
    require_true(lv_obj_is_hidden(kb), "Ready hides the keyboard");

    {
        deck_camera_config_t cfg = {0};
        deck_id_t id;
        lv_obj_t *cell;
        lv_obj_t *badge;
        lv_obj_t *remove;
        lv_area_t badge_area;

        snprintf(cfg.host, sizeof(cfg.host), "%s", "10.10.30.104");
        cfg.port = 8081;
        snprintf(cfg.path, sizeof(cfg.path), "%s", "/");
        id = deck_create_ext(DECK_TYPE_CAMERA, "Office camera", "Office", true);
        require_true(id != DECK_ID_NONE, "camera object is created");
        require_true(deck_camera_set_config(id, &cfg), "camera config is stored");

        ui_sm_post(EVENT_OPEN_HOME);
        pump();
        settle_layout();
        require_true(ui_sm_state() == STATE_HOME, "home opens");
        cell = find_label(ui_content(), "Office camera") != NULL ?
               lv_obj_get_parent(find_label(ui_content(), "Office camera")) : NULL;
        require_true(cell != NULL, "camera launcher tile exists");
        lv_obj_send_event(lv_obj_get_child(cell, 0), LV_EVENT_LONG_PRESSED, NULL);
        pump();
        settle_layout();

        cell = lv_obj_get_parent(find_label(ui_content(), "Office camera"));
        require_true(cell != NULL, "camera tile exists in edit mode");
        badge = lv_obj_get_child(cell, 1);
        require_true(badge != NULL, "camera tile shows a remove badge");
        lv_obj_get_coords(badge, &badge_area);
        require_true(badge_area.x2 - badge_area.x1 == 27,
                "remove badge is the edit-mode badge");
        lv_obj_send_event(badge, LV_EVENT_SHORT_CLICKED, NULL);
        pump();
        settle_layout();

        remove = object_with_label(lv_layer_top(), "Remove");
        require_true(remove != NULL, "remove confirmation offers a Remove action");
        {
            lv_obj_t *title = find_label(lv_layer_top(), "Remove camera?");
            lv_obj_t *cancel = object_with_label(lv_layer_top(), "Cancel");
            lv_obj_t *card;
            lv_obj_t *scrim;

            require_true(title != NULL, "remove confirmation shows the camera title");
            require_true(cancel != NULL, "remove confirmation offers Cancel");
            card = lv_obj_get_parent(title);
            require_true(card != NULL, "remove confirmation has a themed card");
            require_true(lv_color_eq(lv_obj_get_style_bg_color(card, 0), ui_col(COL_CARD)),
                    "remove card uses the DeskDECK card fill");
            require_true(lv_obj_get_style_radius(card, 0) == 22,
                    "remove card uses the DeskDECK card radius");
            require_true(lv_color_eq(lv_obj_get_style_bg_color(remove, 0), ui_col(COL_LIME)),
                    "Remove uses the lime primary fill");
            require_true(!lv_color_eq(lv_obj_get_style_bg_color(cancel, 0), ui_col(COL_LIME)),
                    "Cancel is not the lime primary fill");
            require_true(lv_obj_get_style_border_width(cancel, 0) >= 1,
                    "Cancel uses the outline treatment");
            require_true(lv_color_eq(lv_obj_get_style_border_color(cancel, 0), ui_col(COL_LINE)),
                    "Cancel outline uses the DeskDECK line color");
            scrim = lv_obj_get_parent(card);
            require_true(scrim != NULL && scrim != lv_layer_top(),
                    "remove card sits on a scrim");
            require_true(lv_obj_get_style_bg_opa(scrim, 0) < LV_OPA_COVER,
                    "remove scrim dims Home instead of hiding it");
            {
                lv_area_t card_area;
                lv_area_t cancel_area;
                lv_area_t remove_area;

                lv_obj_get_coords(card, &card_area);
                lv_obj_get_coords(cancel, &cancel_area);
                lv_obj_get_coords(remove, &remove_area);
                {
                    lv_area_t actions_area;

                    lv_obj_get_coords(lv_obj_get_parent(cancel), &actions_area);
                    require_true(cancel_area.y2 <= actions_area.y2,
                            "Cancel fits inside the action row");
                    require_true(remove_area.y2 <= actions_area.y2,
                            "Remove fits inside the action row");
                }
                require_true(cancel_area.y2 <= card_area.y2,
                        "Cancel is not clipped by the card bottom");
                require_true(remove_area.y2 <= card_area.y2,
                        "Remove is not clipped by the card bottom");
                require_true(cancel_area.y1 >= card_area.y1 &&
                             remove_area.y1 >= card_area.y1,
                        "dialog actions sit inside the card");
                require_true(cancel_area.y2 - cancel_area.y1 >= 43,
                        "Cancel keeps its full button height");
                require_true(remove_area.y2 - remove_area.y1 >= 43,
                        "Remove keeps its full button height");
                require_true(card_area.y2 <= TEST_VER && card_area.y1 >= 0,
                        "dialog card fits on screen");
            }
            lv_obj_send_event(card, LV_EVENT_CLICKED, NULL);
            pump();
            settle_layout();
            require_true(find_label(lv_layer_top(), "Remove camera?") != NULL,
                    "tapping the card keeps the dialog open");
            lv_obj_send_event(cancel, LV_EVENT_CLICKED, NULL);
            pump();
            settle_layout();
            require_true(lv_obj_get_child_count(lv_layer_top()) == 0,
                    "Cancel dismisses the dialog");
            {
                deck_obj_t kept;
                require_true(deck_get_obj(id, &kept), "Cancel keeps the camera");
            }
        }
        cell = lv_obj_get_parent(find_label(ui_content(), "Office camera"));
        require_true(cell != NULL, "camera tile is still on Home");
        lv_obj_send_event(lv_obj_get_child(cell, 1), LV_EVENT_SHORT_CLICKED, NULL);
        pump();
        settle_layout();
        remove = object_with_label(lv_layer_top(), "Remove");
        require_true(remove != NULL, "remove action is available again");
        lv_obj_send_event(remove, LV_EVENT_CLICKED, NULL);
        pump();
        settle_layout();

        {
            deck_obj_t gone;
            require_true(!deck_get_obj(id, &gone), "confirming remove deletes the camera");
        }
        require_true(lv_obj_get_child_count(lv_layer_top()) == 0,
                "removing a camera leaves no dialog overlay behind");
        require_true(find_label(ui_content(), "Office camera") == NULL,
                "removed camera tile is gone from Home");
        require_true(find_label(ui_content(), "Focus") != NULL,
                "home stays usable after removing a camera");
    }

    /* The global tick must stay slow; only the live view needs a fast cadence. */
    require_true(ui_test_tick_period() == UI_TICK_PERIOD_MS,
            "global UI tick keeps its defined period");
    require_true(UI_TICK_PERIOD_MS == 200, "global UI tick stays at 200 ms");
    require_true(ui_test_camera_period() == 0,
            "no camera timer is created until the live view opens");

    {
        deck_camera_config_t cfg = {0};
        deck_id_t live_id;

        snprintf(cfg.host, sizeof(cfg.host), "%s", "10.10.30.104");
        cfg.port = 8081;
        snprintf(cfg.path, sizeof(cfg.path), "%s", "/");
        live_id = deck_create_ext(DECK_TYPE_CAMERA, "Live camera", "Office", true);
        require_true(live_id != DECK_ID_NONE, "live camera object is created");
        require_true(deck_camera_set_config(live_id, &cfg), "live camera config is stored");

        scr_camera_select(live_id);
        ui_sm_post(EVENT_OPEN_CAMERA);
        pump();
        settle_layout();
        require_true(ui_sm_state() == STATE_CAMERA, "live view opens");
        require_true(ui_test_camera_period() > 0,
                "live view creates its own refresh timer");
        require_true(ui_test_camera_period() < UI_TICK_PERIOD_MS,
                "camera refresh is faster than the global tick");
        require_true(ui_test_camera_period() <= 40,
                "camera refresh reaches a smooth frame cadence");
        require_true(ui_test_tick_period() == UI_TICK_PERIOD_MS,
                "opening the live view does not speed up the global tick");

        ui_sm_post(EVENT_OPEN_HOME);
        pump();
        settle_layout();
        require_true(ui_test_camera_period() == 0,
                "leaving the live view deletes its refresh timer");
    }

    puts("[PASS] Camera setup uses bottom Test/Save row and Wi-Fi keyboard");
    return 0;
}
