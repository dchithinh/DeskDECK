#include "ui_scr.h"

#include "deck/deck.h"
#include "hal/hal.h"
#include "scr_camera.h"
#include "ui_priv.h"
#include "ui_home_art.h"
#include "ui_theme.h"
#include "weather/weather.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LAUNCHER_ITEMS 18

typedef struct {
    char label[DECK_NAME_LEN];
    const lv_image_dsc_t *ico;
    sm_event_t event;
    deck_id_t id;
    deck_type_t type;
    bool lime;
    bool removable;
    bool has_dot;
    bool dot_on;
} launcher_item_t;

static bool s_edit_mode = false;
static uint32_t s_seq = 0;
static lv_obj_t *s_root = NULL;
static lv_obj_t *s_greet = NULL;
static lv_obj_t *s_weather = NULL;
static lv_obj_t *s_weather_ico = NULL;
static lv_obj_t *s_carousel = NULL;
static deck_id_t s_id_settings = 0;
static deck_id_t s_id_weather = 0;

static launcher_item_t s_items[MAX_LAUNCHER_ITEMS];
static uint8_t s_item_count = 0;
static bool s_items_init = false;
static lv_obj_t *s_cell_btns[MAX_LAUNCHER_ITEMS];
static lv_obj_t *s_cell_badges[MAX_LAUNCHER_ITEMS];

/* Drag & drop state */
static int8_t s_drag_from = -1;
static int8_t s_drag_target = -1;
static bool s_is_dragging = false;
static lv_point_t s_press_pt;
static lv_obj_t *s_drag_ghost = NULL;
static uint32_t s_last_page_scroll = 0;

static void rebuild_launcher(void);
static void poll_home(void);
static void sync_launcher_items(void);
static void on_confirm_camera_delete(lv_event_t *e);

/* --------------------------------------------------------------------------
 * Wiggle Animation
 * -------------------------------------------------------------------------- */

static void anim_wiggle_cb(void *var, int32_t val)
{
    lv_obj_set_style_transform_rotation((lv_obj_t *)var, (int16_t)val, 0);
}

static void apply_wiggle(lv_obj_t *target, bool reverse)
{
    lv_anim_t a;

    lv_anim_init(&a);
    lv_anim_set_var(&a, target);
    lv_anim_set_values(&a, reverse ? 20 : -20, reverse ? -20 : 20);
    lv_anim_set_duration(&a, 140);
    lv_anim_set_playback_duration(&a, 140);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)anim_wiggle_cb);
    lv_anim_start(&a);
}

/* --------------------------------------------------------------------------
 * Drag & Drop Reordering Helpers
 * -------------------------------------------------------------------------- */

static void reorder_items(uint8_t from, uint8_t to)
{
    launcher_item_t tmp;
    uint8_t i;

    if (from == to || from >= s_item_count || to >= s_item_count) {
        return;
    }
    tmp = s_items[from];
    if (from < to) {
        for (i = from; i < to; i++) {
            s_items[i] = s_items[i + 1];
        }
    } else {
        for (i = from; i > to; i--) {
            s_items[i] = s_items[i - 1];
        }
    }
    s_items[to] = tmp;
}

/* Drag ghost = a copy of a voyage crew tile (same portrait / brass medal +
   icon and label as build_tile_icon), lifted with a shadow. */
static lv_obj_t *create_drag_ghost(lv_obj_t *parent, const launcher_item_t *d)
{
    lv_obj_t *ghost = lv_button_create(parent);
    lv_obj_t *sym;
    lv_obj_t *label;
    const lv_image_dsc_t *portrait = NULL;

    if (d->event == EVENT_OPEN_FOCUS) portrait = &ui_home_robin;
    else if (d->event == EVENT_OPEN_WEATHER) portrait = &ui_home_nami;
    else if (d->event == EVENT_OPEN_MUSIC) portrait = &ui_home_brook;
    else if (d->event == EVENT_OPEN_SETTINGS) portrait = &ui_home_franky;
    else if (d->event == EVENT_OPEN_CAMERA) portrait = &ui_home_zoro;
    else if (strcmp(d->label, "Radio") == 0) portrait = &ui_home_snail;

    ui_strip(ghost);
    lv_obj_set_floating(ghost, true);
    lv_obj_set_clickable(ghost, false);
    lv_obj_set_size(ghost, 150, 66);
    ui_style_crew_button(ghost);
    lv_obj_set_flex_flow(ghost, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ghost, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(ghost, 5, 0);
    lv_obj_set_style_pad_column(ghost, 5, 0);
    /* lift it off the grid so it reads as picked up */
    lv_obj_set_style_shadow_width(ghost, 24, 0);
    lv_obj_set_style_shadow_color(ghost, lv_color_hex(0x000000), 0);
    lv_obj_set_style_shadow_opa(ghost, LV_OPA_50, 0);

    if (portrait != NULL) {
        sym = lv_image_create(ghost);
        lv_image_set_src(sym, portrait);
        lv_obj_set_size(sym, 50, 50);
    } else {
        lv_obj_t *medal = lv_obj_create(ghost);
        ui_strip(medal);
        lv_obj_set_size(medal, 50, 50);
        lv_obj_set_style_radius(medal, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(medal, ui_col(0x153F59), 0);
        lv_obj_set_style_bg_opa(medal, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(medal, 2, 0);
        lv_obj_set_style_border_color(medal, ui_col(0xC99642), 0);
        sym = ui_icon(medal, d->ico, 23, 0xF8E9C4);
        lv_obj_center(sym);
    }

    label = ui_label(ghost, d->label, &ui_font_home_button, 0x183F52);
    lv_obj_set_width(label, lv_pct(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    return ghost;
}

static void set_cell_target_highlight(uint8_t idx, bool highlight)
{
    lv_obj_t *icon;
    bool lime;

    if (idx >= s_item_count || s_cell_btns[idx] == NULL) {
        return;
    }
    icon = s_cell_btns[idx];
    lime = s_items[idx].lime;
    if (highlight) {
        lv_obj_set_style_border_color(icon, ui_col(COL_LIME), 0);
        lv_obj_set_style_border_width(icon, 3, 0);
    } else {
        lv_obj_set_style_border_color(icon, lime ? lv_color_hex(0x5F6C39) : ui_col(0x3A3D36), 0);
        lv_obj_set_style_border_width(icon, 1, 0);
    }
}

static int8_t find_hover_cell(lv_point_t pt)
{
    uint8_t j;

    for (j = 0; j < s_item_count; j++) {
        lv_area_t a;

        if (s_cell_btns[j] == NULL) {
            continue;
        }
        lv_obj_get_coords(s_cell_btns[j], &a);
        if (pt.x >= a.x1 && pt.x <= a.x2 && pt.y >= a.y1 && pt.y <= a.y2) {
            return (int8_t)j;
        }
    }
    return -1;
}

static void check_edge_scroll(lv_point_t pt)
{
    uint32_t now;
    int32_t scroll_x;
    int cur_page;
    int total_pages;

    if (s_carousel == NULL) {
        return;
    }
    total_pages = (s_item_count + 5) / 6;
    if (total_pages <= 1) {
        return;
    }

    scroll_x = lv_obj_get_scroll_x(s_carousel);
    cur_page = (scroll_x + 218) / 436;

    now = lv_tick_get();
    if (lv_tick_elaps(s_last_page_scroll) < 1000) {
        return;
    }

    /* Only switch pages when the pointer is at the very screen edge */
    if (pt.x >= 472 && cur_page < total_pages - 1) {
        lv_obj_scroll_to_x(s_carousel, (cur_page + 1) * 436, LV_ANIM_ON);
        s_last_page_scroll = now;
    } else if (pt.x <= 8 && cur_page > 0) {
        lv_obj_scroll_to_x(s_carousel, (cur_page - 1) * 436, LV_ANIM_ON);
        s_last_page_scroll = now;
    }
}

static void set_drag_badge_state(int8_t drag_from, bool moving)
{
    if (drag_from < 0 || drag_from >= MAX_LAUNCHER_ITEMS) {
        return;
    }
    if (s_cell_badges[drag_from] == NULL) {
        return;
    }
    if (moving) {
        lv_obj_set_style_bg_color(s_cell_badges[drag_from], ui_col(0x4A4D45), 0);
        lv_obj_set_style_opa(s_cell_badges[drag_from], LV_OPA_30, 0);
    } else {
        lv_obj_set_style_bg_color(s_cell_badges[drag_from], ui_col(COL_LIME), 0);
        lv_obj_set_style_opa(s_cell_badges[drag_from], LV_OPA_COVER, 0);
    }
}

static void handle_tile_drag_event(lv_event_t *e, uint8_t idx)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_indev_t *indev = lv_indev_active();
    lv_point_t pt;

    if (!s_edit_mode || indev == NULL) {
        return;
    }
    lv_indev_get_point(indev, &pt);

    if (code == LV_EVENT_PRESSED) {
        if (idx < s_item_count) {
            s_drag_from = (int8_t)idx;
            s_drag_target = (int8_t)idx;
            s_press_pt = pt;
            s_is_dragging = false;
        }
    } else if (code == LV_EVENT_PRESSING) {
        if (s_drag_from >= 0) {
            if (!s_is_dragging && (abs(pt.x - s_press_pt.x) > 8 || abs(pt.y - s_press_pt.y) > 8)) {
                s_is_dragging = true;
                if (s_carousel != NULL) {
                    lv_obj_set_scrollable(s_carousel, false);
                }
                s_drag_ghost = create_drag_ghost(s_root, &s_items[s_drag_from]);
                if (s_cell_btns[s_drag_from] != NULL) {
                    lv_obj_set_style_opa(s_cell_btns[s_drag_from], LV_OPA_30, 0);
                }
                set_drag_badge_state(s_drag_from, true);
            }
            if (s_is_dragging && s_drag_ghost != NULL) {
                int8_t new_target;

                lv_obj_set_pos(s_drag_ghost, pt.x - 75, pt.y - 33);
                check_edge_scroll(pt);

                new_target = find_hover_cell(pt);
                if (new_target < 0) {
                    new_target = s_drag_from;
                }
                if (new_target != s_drag_target) {
                    if (s_drag_target >= 0 && s_drag_target != s_drag_from) {
                        set_cell_target_highlight((uint8_t)s_drag_target, false);
                    }
                    s_drag_target = new_target;
                    if (s_drag_target >= 0 && s_drag_target != s_drag_from) {
                        set_cell_target_highlight((uint8_t)s_drag_target, true);
                    }
                }
            }
        }
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        set_drag_badge_state(s_drag_from, false);
        if (s_carousel != NULL) {
            lv_obj_set_scrollable(s_carousel, true);
        }
        if (s_is_dragging) {
            if (s_drag_ghost != NULL) {
                lv_obj_delete(s_drag_ghost);
                s_drag_ghost = NULL;
            }
            if (s_drag_target >= 0 && s_drag_target != s_drag_from) {
                set_cell_target_highlight((uint8_t)s_drag_target, false);
                reorder_items((uint8_t)s_drag_from, (uint8_t)s_drag_target);
            }
            s_is_dragging = false;
            s_drag_from = -1;
            s_drag_target = -1;
            rebuild_launcher();
        } else {
            if (s_drag_from >= 0 && s_cell_btns[s_drag_from] != NULL) {
                lv_obj_set_style_opa(s_cell_btns[s_drag_from], LV_OPA_COVER, 0);
            }
            s_drag_from = -1;
            s_drag_target = -1;
        }
    }
}

/* --------------------------------------------------------------------------
 * Event Handlers
 * -------------------------------------------------------------------------- */

static void on_done_click(lv_event_t *e)
{
    (void)e;
    s_edit_mode = false;
    rebuild_launcher();
}

static void close_camera_dialog(lv_obj_t *dialog)
{
    if (dialog != NULL) {
        lv_obj_delete_async(dialog);
    }
}

/* Tapping the dimmed background dismisses the dialog; the card is clickable so taps
   on its empty areas are absorbed instead of reaching the scrim. */
static void on_camera_scrim_click(lv_event_t *e)
{
    close_camera_dialog(lv_event_get_target(e));
}

static void on_camera_dialog_cancel(lv_event_t *e)
{
    lv_obj_t *button = lv_event_get_target(e);
    lv_obj_t *actions = lv_obj_get_parent(button);
    lv_obj_t *card = lv_obj_get_parent(actions);
    lv_obj_t *scrim = lv_obj_get_parent(card);

    lv_event_stop_bubbling(e);
    close_camera_dialog(scrim);
}

static lv_obj_t *build_camera_dialog(deck_id_t id)
{
    lv_obj_t *scrim;
    lv_obj_t *card;
    lv_obj_t *ico_box;
    lv_obj_t *actions;
    lv_obj_t *cancel;
    lv_obj_t *remove;

    scrim = lv_obj_create(lv_layer_top());
    ui_strip(scrim);
    lv_obj_set_clickable(scrim, true);
    lv_obj_set_size(scrim, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(scrim, ui_col(0x11120F), 0);
    lv_obj_set_style_bg_opa(scrim, (lv_opa_t)184, 0);
    lv_obj_add_event_cb(scrim, on_camera_scrim_click, LV_EVENT_CLICKED, NULL);

    card = lv_obj_create(scrim);
    ui_strip(card);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(card, 340, 0);
    lv_obj_set_style_pad_all(card, 16, 0);
    lv_obj_set_style_pad_top(card, 18, 0);
    lv_obj_set_style_pad_gap(card, 6, 0);
    lv_obj_set_style_bg_color(card, ui_col(COL_CARD), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_border_color(card, ui_col(COL_LINE), 0);
    lv_obj_set_style_radius(card, 22, 0);
    lv_obj_set_style_shadow_width(card, 24, 0);
    lv_obj_set_style_shadow_color(card, ui_col(0x000000), 0);
    lv_obj_set_style_shadow_opa(card, (lv_opa_t)110, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
            LV_FLEX_ALIGN_CENTER);
    lv_obj_center(card);
    lv_obj_set_clickable(card, true);
    ico_box = lv_obj_create(card);
    ui_strip(ico_box);
    lv_obj_set_size(ico_box, 46, 46);
    lv_obj_set_style_radius(ico_box, 15, 0);
    lv_obj_set_style_bg_color(ico_box, ui_col(COL_ICON_BG), 0);
    lv_obj_set_style_bg_opa(ico_box, LV_OPA_COVER, 0);
    ui_icon(ico_box, &ui_ico_camera, 22, COL_LIME);
    lv_obj_center(lv_obj_get_child(ico_box, 0));

    ui_label(card, "Remove camera?", &ui_font_sg_16, COL_INK);    {
        lv_obj_t *body = ui_label(card, "This removes its saved connection settings.",
                                  &ui_font_dm_11, COL_MUTED);

        lv_obj_set_width(body, lv_pct(100));
        lv_obj_set_style_text_align(body, LV_TEXT_ALIGN_CENTER, 0);
    }

    actions = lv_obj_create(card);
    ui_strip(actions);
    lv_obj_set_width(actions, lv_pct(100));
    /* Grow to the button height: a fixed 44px box plus 9px top padding would clip the
       44px buttons by 5px at draw time. */
    lv_obj_set_height(actions, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(actions, 9, 0);
    lv_obj_set_style_pad_bottom(actions, 0, 0);
    lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(actions, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
            LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(actions, 8, 0);

    cancel = lv_button_create(actions);
    ui_strip(cancel);
    ui_clickable(cancel);
    lv_obj_set_flex_grow(cancel, 1);
    lv_obj_set_height(cancel, 44);
    ui_style_outline_button(cancel);
    lv_obj_center(ui_label(cancel, "Cancel", &ui_font_sg_16, COL_INK));
    lv_obj_add_event_cb(cancel, on_camera_dialog_cancel, LV_EVENT_CLICKED, NULL);

    remove = lv_button_create(actions);
    ui_strip(remove);
    ui_clickable(remove);
    lv_obj_set_flex_grow(remove, 1);
    lv_obj_set_height(remove, 44);
    ui_style_primary_button(remove);
    lv_obj_center(ui_label(remove, "Remove", &ui_font_sg_16, COL_LIME_INK));
    lv_obj_add_event_cb(remove, on_confirm_camera_delete, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)id);
    return scrim;
}

static void on_delete_badge(lv_event_t *e)
{
    deck_id_t id = (deck_id_t)(uintptr_t)lv_event_get_user_data(e);
    uint8_t i;
    deck_obj_t object;

    lv_event_stop_bubbling(e);
    if (deck_get_obj(id, &object) && object.type == DECK_TYPE_CAMERA) {
        (void)build_camera_dialog(id);
        return;
    }
    (void)deck_set_pinned(id, false);
    deck_sync_notify();

    /* Remove from local items array */
    for (i = 0; i < s_item_count; i++) {
        if (s_items[i].id == id) {
            uint8_t j;
            for (j = i; j + 1 < s_item_count; j++) {
                s_items[j] = s_items[j + 1];
            }
            s_item_count--;
            break;
        }
    }
    rebuild_launcher();
}

static void on_confirm_camera_delete(lv_event_t *e)
{
    deck_id_t id = (deck_id_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t *button = lv_event_get_target(e);
    lv_obj_t *actions = lv_obj_get_parent(button);
    lv_obj_t *card = lv_obj_get_parent(actions);
    lv_obj_t *scrim = lv_obj_get_parent(card);

    (void)deck_delete(id);
    deck_sync_notify();
    close_camera_dialog(scrim);
    s_items_init = false;
    rebuild_launcher();
}

static void on_tile_long_press(lv_event_t *e)
{
    (void)e;
    if (!s_edit_mode) {
        s_edit_mode = true;
        rebuild_launcher();
    }
}

static void on_tile_click(lv_event_t *e)
{
    const launcher_item_t *item = lv_event_get_user_data(e);

    if (item == NULL || s_edit_mode) {
        return;
    }
    if (item->type == DECK_TYPE_LIGHT || item->type == DECK_TYPE_FAN) {
        (void)deck_act_toggle(item->id);
        poll_home();
        return;
    }
    if (item->type == DECK_TYPE_CAMERA) {
        deck_id_t cam = deck_find(DECK_TYPE_CAMERA);
        if (cam != DECK_ID_NONE) {
            scr_camera_select(cam);
            ui_sm_post(EVENT_OPEN_CAMERA);
        } else {
            scr_camera_begin_add();
            ui_sm_post(EVENT_OPEN_CAMERA_SETUP);
        }
        return;
    }
    if (item->event != EVENT_NONE) {
        ui_sm_post(item->event);
    }
}

static void on_tile_cell_event(lv_event_t *e)
{
    uint8_t idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    handle_tile_drag_event(e, idx);
}

/* --------------------------------------------------------------------------
 * Tile Construction
 * -------------------------------------------------------------------------- */

static lv_obj_t *build_delete_badge(lv_obj_t *cell, deck_id_t id)
{
    lv_obj_t *badge = lv_button_create(cell);
    lv_obj_t *ico;

    ui_strip(badge);
    ui_clickable(badge);
    lv_obj_set_floating(badge, true);
    lv_obj_set_size(badge, 28, 28);
    lv_obj_set_style_radius(badge, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(badge, ui_col(COL_LIME), 0);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(badge, 2, 0);
    lv_obj_set_style_border_color(badge, ui_col(0x1C1E1A), 0);
    lv_obj_align(badge, LV_ALIGN_TOP_RIGHT, -14, 0);

    ico = ui_icon(badge, &ui_ico_minus, 16, COL_LIME_INK);
    lv_obj_center(ico);
    lv_obj_add_event_cb(badge, on_delete_badge, LV_EVENT_SHORT_CLICKED, (void *)(uintptr_t)id);
    return badge;
}

static void build_status_dot(lv_obj_t *icon, bool on)
{
    lv_obj_t *dot = lv_obj_create(icon);

    ui_strip(dot);
    lv_obj_set_floating(dot, true);
    lv_obj_set_size(dot, 9, 9);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(dot, ui_col(on ? COL_LIME : 0x55584F), 0);
    lv_obj_set_style_border_width(dot, 2, 0);
    lv_obj_set_style_border_color(dot, ui_col(COL_BG), 0);
    lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -8, 8);
}

static lv_obj_t *build_tile_icon(lv_obj_t *cell, const launcher_item_t *d,
                                 bool odd, uint16_t width)
{
    lv_obj_t *icon = lv_button_create(cell);
    lv_obj_t *sym;
    lv_obj_t *label;
    const lv_image_dsc_t *portrait = NULL;

    if (d->event == EVENT_OPEN_FOCUS) portrait = &ui_home_robin;
    else if (d->event == EVENT_OPEN_WEATHER) portrait = &ui_home_nami;
    else if (d->event == EVENT_OPEN_MUSIC) portrait = &ui_home_brook;
    else if (d->event == EVENT_OPEN_SETTINGS) portrait = &ui_home_franky;
    else if (d->event == EVENT_OPEN_CAMERA) portrait = &ui_home_zoro;
    else if (strcmp(d->label, "Radio") == 0) portrait = &ui_home_snail;

    ui_strip(icon);
    ui_clickable(icon);
    lv_obj_set_size(icon, lv_pct(100), 63);
    ui_style_crew_button(icon);
    lv_obj_set_flex_flow(icon, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(icon, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(icon, 5, 0);
    lv_obj_set_style_pad_column(icon, 5, 0);

    if (portrait != NULL) {
        sym = lv_image_create(icon);
        lv_image_set_src(sym, portrait);
        lv_obj_set_size(sym, 50, 50);
    } else {
        lv_obj_t *medal = lv_obj_create(icon);
        ui_strip(medal);
        lv_obj_set_size(medal, 50, 50);
        lv_obj_set_style_radius(medal, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(medal, ui_col(0x153F59), 0);
        lv_obj_set_style_bg_opa(medal, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(medal, 2, 0);
        lv_obj_set_style_border_color(medal, ui_col(0xC99642), 0);
        sym = ui_icon(medal, d->ico, 23, 0xF8E9C4);
        lv_obj_center(sym);
    }

    label = ui_label(icon, d->label, &ui_font_home_button, 0x183F52);
    lv_obj_set_width(label, lv_pct(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);

    if (s_edit_mode) {
        apply_wiggle(icon, odd);
    }
    return icon;
}

static lv_obj_t *make_launcher_cell(lv_obj_t *page, const launcher_item_t *d,
                                    uint8_t idx, uint16_t width, int x, int y)
{
    lv_obj_t *base = lv_image_create(page);
    lv_obj_t *cell;
    lv_obj_t *icon;

    lv_obj_set_floating(base, true);
    lv_obj_set_clickable(base, false);
    lv_obj_set_pos(base, x - 12, y - 12);
    lv_image_set_src(base, width == 211 ? &ui_home_button_large
                           : width == 210 ? &ui_home_button_medium
                                          : &ui_home_button_small);

    cell = lv_obj_create(page);

    ui_strip(cell);
    lv_obj_set_clickable(cell, false);
    lv_obj_set_width(cell, width);
    lv_obj_set_height(cell, 63);
    lv_obj_set_style_min_width(cell, 0, 0);
    lv_obj_set_overflow_visible(cell, true);

    icon = build_tile_icon(cell, d, (idx % 2) != 0, width);

    lv_obj_add_event_cb(icon, on_tile_click, LV_EVENT_SHORT_CLICKED, (void *)d);
    lv_obj_add_event_cb(icon, on_tile_long_press, LV_EVENT_LONG_PRESSED, (void *)(uintptr_t)idx);
    lv_obj_add_event_cb(icon, on_tile_cell_event, LV_EVENT_ALL, (void *)(uintptr_t)idx);

    if (d->has_dot) {
        build_status_dot(icon, d->dot_on);
    }

    if (s_edit_mode && d->removable) {
        lv_obj_t *b = build_delete_badge(cell, d->id);
        if (idx < MAX_LAUNCHER_ITEMS) {
            s_cell_badges[idx] = b;
        }
    } else if (idx < MAX_LAUNCHER_ITEMS) {
        s_cell_badges[idx] = NULL;
    }

    if (idx < MAX_LAUNCHER_ITEMS) {
        s_cell_btns[idx] = icon;
    }
    return cell;
}

static lv_obj_t *make_page(lv_obj_t *carousel, const launcher_item_t *items, uint8_t count, uint8_t page_offset)
{
    lv_obj_t *page = lv_obj_create(carousel);
    uint8_t i;

    ui_strip(page);
    lv_obj_set_width(page, 428);
    lv_obj_set_height(page, 152);
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(page, 7, 0);
    lv_obj_set_style_pad_row(page, 5, 0);
    lv_obj_set_overflow_visible(page, true);

    for (i = 0; i < count; i++) {
        uint16_t width = count == 5 && i >= 3 ? (i == 3 ? 210 : 211) : 138;
        int x = i < 3 ? i * 145 : (count == 5 ? (i - 3) * 217 : (i - 3) * 145);
        int y = i < 3 ? 0 : 68;
        make_launcher_cell(page, &items[i], page_offset + i, width, x, y);
    }
    return page;
}

/* --------------------------------------------------------------------------
 * Items Model Synchronization
 * -------------------------------------------------------------------------- */

static void map_pinned_to_item(const deck_obj_t *o, launcher_item_t *item)
{
    memset(item, 0, sizeof(*item));
    item->id = o->id;
    item->type = o->type;
    item->removable = true;
    snprintf(item->label, sizeof(item->label), "%s", o->name[0] ? o->name : "Device");

    switch (o->type) {
    case DECK_TYPE_LIGHT:
        item->ico = &ui_ico_bulb;
        item->has_dot = true;
        item->dot_on = o->attr.light.on;
        break;
    case DECK_TYPE_FAN:
        item->ico = &ui_ico_fan;
        item->has_dot = true;
        item->dot_on = o->attr.fan.on;
        break;
    case DECK_TYPE_CLIMATE:
        item->ico = &ui_ico_thermometer;
        item->event = EVENT_OPEN_ROOM;
        break;
    case DECK_TYPE_WEATHER:
        item->ico = &ui_ico_sun;
        item->event = EVENT_OPEN_WEATHER;
        break;
    case DECK_TYPE_PLAYER:
        item->ico = &ui_ico_play;
        item->event = EVENT_OPEN_MUSIC;
        break;
    case DECK_TYPE_FOCUS:
        item->ico = &ui_ico_focus;
        item->event = EVENT_OPEN_FOCUS;
        break;
    case DECK_TYPE_CAMERA:
        item->ico = &ui_ico_camera;
        item->event = EVENT_OPEN_CAMERA;
        break;
    default:
        item->ico = &ui_ico_spark;
        item->event = EVENT_OPEN_ROOM;
        break;
    }
}

static void sync_launcher_items(void)
{
    deck_id_t pinned_ids[DECK_OBJ_MAX];
    deck_obj_t pinned_one;
    uint8_t p_count = deck_get_pinned_ids(pinned_ids, DECK_OBJ_MAX);
    uint8_t p_idx;

    if (!s_items_init) {
        s_item_count = 0;
        /* Core Apps */
        {
            launcher_item_t *it = &s_items[s_item_count++];
            memset(it, 0, sizeof(*it));
            snprintf(it->label, sizeof(it->label), "Focus");
            it->ico = &ui_ico_focus;
            it->event = EVENT_OPEN_FOCUS;
            it->lime = true;
        }
        {
            launcher_item_t *it = &s_items[s_item_count++];
            memset(it, 0, sizeof(*it));
            snprintf(it->label, sizeof(it->label), "Weather");
            it->ico = &ui_ico_sun;
            it->event = EVENT_OPEN_WEATHER;
        }
        /* Music tile temporarily removed from Home.
        {
            launcher_item_t *it = &s_items[s_item_count++];
            memset(it, 0, sizeof(*it));
            snprintf(it->label, sizeof(it->label), "Music");
            it->ico = &ui_ico_music;
            it->event = EVENT_OPEN_MUSIC;
        }
        */
        {
            launcher_item_t *it = &s_items[s_item_count++];
            memset(it, 0, sizeof(*it));
            snprintf(it->label, sizeof(it->label), "Settings");
            it->ico = &ui_ico_settings;
            it->event = EVENT_OPEN_SETTINGS;
        }
        {
            launcher_item_t *it = &s_items[s_item_count++];
            memset(it, 0, sizeof(*it));
            snprintf(it->label, sizeof(it->label), "Camera");
            it->ico = &ui_ico_camera;
            it->event = EVENT_OPEN_CAMERA;
            it->type = DECK_TYPE_CAMERA;
        }
        /* Pinned items from database */
        for (p_idx = 0; p_idx < p_count && s_item_count < MAX_LAUNCHER_ITEMS - 1; p_idx++) {
            if (deck_get_obj(pinned_ids[p_idx], &pinned_one) &&
                    pinned_one.type != DECK_TYPE_WEATHER &&
                    pinned_one.type != DECK_TYPE_CAMERA) {
                map_pinned_to_item(&pinned_one, &s_items[s_item_count++]);
            }
        }
        s_items_init = true;
        return;
    }

    /* Update existing items and insert newly added pinned objects */
    for (p_idx = 0; p_idx < p_count; p_idx++) {
        deck_id_t pid = pinned_ids[p_idx];
        bool found = false;
        uint8_t i;

        if (!deck_get_obj(pid, &pinned_one)) {
            continue;
        }
        if (pinned_one.type == DECK_TYPE_WEATHER ||
                pinned_one.type == DECK_TYPE_CAMERA) {
            continue;
        }
        for (i = 0; i < s_item_count; i++) {
            if (s_items[i].removable && s_items[i].id == pid) {
                found = true;
                if (s_items[i].type == DECK_TYPE_CAMERA) {
                    snprintf(s_items[i].label, sizeof(s_items[i].label), "%s", pinned_one.name);
                }
                if (s_items[i].type == DECK_TYPE_LIGHT) {
                    s_items[i].dot_on = pinned_one.attr.light.on;
                } else if (s_items[i].type == DECK_TYPE_FAN) {
                    s_items[i].dot_on = pinned_one.attr.fan.on;
                }
                break;
            }
        }
        if (!found && s_item_count < MAX_LAUNCHER_ITEMS) {
            uint8_t ins = s_item_count > 0 ? (s_item_count - 1) : 0;
            s_items[s_item_count] = s_items[ins];
            map_pinned_to_item(&pinned_one, &s_items[ins]);
            s_item_count++;
        }
    }
}

static void on_weather_chip(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_WEATHER);
}

/* --------------------------------------------------------------------------
 * Top Welcome Row (Greeting + Weather / Done Button)
 * -------------------------------------------------------------------------- */

static lv_obj_t *build_welcome_row(lv_obj_t *parent)
{
    lv_obj_t *row;
    lv_obj_t *left;
    lv_obj_t *title;
    deck_obj_t set;
    deck_obj_t wx;
    bool has_set = deck_get_obj(s_id_settings, &set);
    bool has_wx = deck_get_obj(s_id_weather, &wx);
    char buf[16];

    row = lv_obj_create(parent);
    ui_strip(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_margin_top(row, 8, 0);
    lv_obj_set_style_margin_bottom(row, 12, 0);

    left = lv_obj_create(row);
    ui_strip(left);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(left, 4, 0);

    s_greet = ui_label(left, has_set ? set.attr.settings.time.greeting : "", &ui_font_dm_16, COL_MUTED);
    lv_obj_set_style_text_letter_space(s_greet, 2, 0);

    title = ui_label(left, "DeskDeck", &ui_font_sg_27, COL_INK);
    lv_obj_set_style_translate_y(title, 4, 0);

    if (s_edit_mode) {
        lv_obj_t *done = lv_button_create(row);
        lv_obj_t *lab;

        ui_strip(done);
        ui_clickable(done);
        lv_obj_set_size(done, 64, 35);
        lv_obj_set_style_radius(done, 99, 0);
        lv_obj_set_style_bg_color(done, ui_col(COL_LIME), 0);
        lv_obj_set_style_bg_opa(done, LV_OPA_COVER, 0);

        lab = ui_label(done, "Done", &ui_font_dm_11, COL_LIME_INK);
        lv_obj_center(lab);
        lv_obj_add_event_cb(done, on_done_click, LV_EVENT_SHORT_CLICKED, NULL);
        s_weather = NULL;
        s_weather_ico = NULL;
    } else {
        lv_obj_t *chip = lv_button_create(row);

        ui_strip(chip);
        ui_style_card(chip);
        lv_obj_set_size(chip, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_style_radius(chip, 99, 0);
        lv_obj_set_style_pad_hor(chip, 12, 0);
        lv_obj_set_style_pad_ver(chip, 8, 0);
        lv_obj_set_flex_flow(chip, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(chip, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(chip, 7, 0);

        s_weather_ico = ui_icon(chip,
                                ui_weather_kind_icon(has_wx && wx.attr.weather.live
                                                         ? weather_kind_from_code(
                                                               wx.attr.weather.code)
                                                         : WEATHER_KIND_CLOUD,
                                                     has_wx && wx.attr.weather.live),
                                20, COL_LIME);
        if (has_wx && wx.attr.weather.live) {
            snprintf(buf, sizeof(buf), "+%d°", (int)wx.attr.weather.temp_c);
        } else {
            snprintf(buf, sizeof(buf), "--");
        }
        s_weather = ui_label(chip, buf, &ui_font_sg_16, COL_INK);
        lv_obj_set_style_text_letter_space(s_weather, 1, 0);
        ui_clickable(chip);
        lv_obj_add_event_cb(chip, on_weather_chip, LV_EVENT_SHORT_CLICKED, NULL);
    }
    return row;
}

/* --------------------------------------------------------------------------
 * Home Layout Rebuilding
 * -------------------------------------------------------------------------- */

static lv_obj_t *home_decor(lv_obj_t *parent, int x, int y, int w, int h,
                            uint32_t color, lv_opa_t opa, int radius)
{
    lv_obj_t *obj = lv_obj_create(parent);
    ui_strip(obj);
    lv_obj_set_floating(obj, true);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_bg_color(obj, ui_col(color), 0);
    lv_obj_set_style_bg_opa(obj, opa, 0);
    lv_obj_set_style_radius(obj, radius, 0);
    return obj;
}

static void build_voyage_scene(lv_obj_t *root)
{
    lv_obj_t *mark;
    lv_obj_t *hero;
    lv_obj_t *sea;
    lv_obj_t *ship;
    lv_obj_t *label;
    int i;

    /* Light chart grid under the hero and controls. */
    for (i = 40; i < 480; i += 40) {
        home_decor(root, i, 0, 1, 480, 0xBCAB87, (lv_opa_t)23, 0);
        home_decor(root, 0, i, 480, 1, 0xBCAB87, (lv_opa_t)23, 0);
    }

    mark = lv_image_create(root);
    lv_obj_set_floating(mark, true);
    lv_image_set_src(mark, &ui_home_logo);
    lv_obj_set_pos(mark, 16, 10);
    lv_obj_set_size(mark, 52, 52);
    lv_obj_set_clickable(mark, false);

    label = ui_label(root, "DESKDECK", &ui_font_home_brand, 0xA8543E);
    lv_obj_set_floating(label, true);
    lv_obj_set_pos(label, 70, 19);
    lv_obj_set_style_text_letter_space(label, 1, 0);
    label = ui_label(root, "Set sail!", &ui_font_home_title, 0x17475B);
    lv_obj_set_floating(label, true);
    lv_obj_set_pos(label, 70, 33);

    if (s_edit_mode) {
        lv_obj_t *base = lv_image_create(root);
        lv_obj_t *done = lv_button_create(root);
        lv_obj_set_floating(base, true);
        lv_obj_set_pos(base, 372, 6);
        lv_image_set_src(base, &ui_home_button_done);
        lv_obj_set_clickable(base, false);
        ui_strip(done);
        ui_clickable(done);
        lv_obj_set_floating(done, true);
        lv_obj_set_pos(done, 384, 18);
        lv_obj_set_size(done, 70, 34);
        ui_style_crew_button(done);
        lv_obj_center(ui_label(done, "Done", &ui_font_home_button, 0x17475B));
        lv_obj_add_event_cb(done, on_done_click, LV_EVENT_SHORT_CLICKED, NULL);
    } else {
        label = ui_label(root, "GRAND LINE / 01", &ui_font_home_meta, 0xA8543E);
        lv_obj_set_floating(label, true);
        lv_obj_align(label, LV_ALIGN_TOP_RIGHT, -20, 18);
        lv_obj_set_style_text_letter_space(label, 1, 0);
    }

    home_decor(root, 22, 91, 436, 207, 0xB99865, LV_OPA_COVER, 20);
    hero = home_decor(root, 22, 86, 436, 205, 0x103D5C, LV_OPA_COVER, 20);
    lv_obj_set_style_border_width(hero, 2, 0);
    lv_obj_set_style_border_color(hero, ui_col(0xE8CB8E), 0);
    lv_obj_set_style_shadow_width(hero, 14, 0);
    lv_obj_set_style_shadow_ofs_y(hero, 10, 0);
    lv_obj_set_style_shadow_color(hero, ui_col(0x0E323D), 0);
    lv_obj_set_style_shadow_opa(hero, (lv_opa_t)72, 0);
    sea = lv_image_create(hero);
    lv_image_set_src(sea, &ui_home_sea);
    lv_obj_set_pos(sea, 2, 2);
    lv_obj_set_size(sea, 432, 201);
    lv_obj_set_clickable(sea, false);

    ship = lv_image_create(root);
    lv_obj_set_floating(ship, true);
    lv_image_set_src(ship, &ui_home_ship);
    lv_obj_set_pos(ship, 56, 33);
    lv_obj_set_size(ship, 390, 270);
    lv_obj_set_clickable(ship, false);

    label = ui_label(root, "CREW DECK", &ui_font_home_section, 0x8F6040);
    lv_obj_set_floating(label, true);
    lv_obj_set_pos(label, 31, 307);
    lv_obj_set_style_text_letter_space(label, 1, 0);
}

static void rebuild_launcher(void)
{
    int32_t scroll_x = 0;
    uint8_t offset;
    uint8_t i;

    if (s_root == NULL) {
        return;
    }
    if (s_carousel != NULL) {
        scroll_x = lv_obj_get_scroll_x(s_carousel);
    }
    for (i = 0; i < MAX_LAUNCHER_ITEMS; i++) {
        s_cell_btns[i] = NULL;
        s_cell_badges[i] = NULL;
    }
    lv_obj_clean(s_root);

    build_voyage_scene(s_root);

    s_carousel = lv_obj_create(s_root);
    ui_strip(s_carousel);
    lv_obj_set_floating(s_carousel, true);
    lv_obj_set_pos(s_carousel, 26, 326);
    lv_obj_set_clickable(s_carousel, true);
    lv_obj_set_scrollable(s_carousel, true);
    lv_obj_set_scroll_one(s_carousel, true);
    lv_obj_set_overflow_visible(s_carousel, true);
    lv_obj_set_size(s_carousel, 428, 152);
    lv_obj_set_flex_flow(s_carousel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_carousel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scroll_dir(s_carousel, LV_DIR_HOR);
    lv_obj_set_scroll_snap_x(s_carousel, LV_SCROLL_SNAP_START);
    lv_obj_set_scroll_elastic(s_carousel, false);

    sync_launcher_items();

    for (offset = 0; offset < s_item_count; offset += 6) {
        uint8_t page_len = (s_item_count - offset < 6) ? (s_item_count - offset) : 6;
        make_page(s_carousel, &s_items[offset], page_len, offset);
    }

    if (scroll_x > 0) {
        lv_obj_scroll_to_x(s_carousel, scroll_x, LV_ANIM_OFF);
    }

    s_seq = 0;
    poll_home();
}

static void enter_home(lv_obj_t *root)
{
    s_root = root;
    ui_chrome_set_idle(true);
    lv_obj_set_style_pad_all(root, 0, 0);
    /* match the screen to the parchment root so the fade-in has no dark flash */
    lv_obj_set_style_bg_color(lv_screen_active(), ui_col(0xF5ECD7), 0);
    lv_obj_set_style_bg_color(root, ui_col(0xF5ECD7), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    s_id_weather = deck_create(DECK_TYPE_WEATHER, "Weather");

    rebuild_launcher();
}

static void poll_home(void)
{
    uint32_t seq;
    char buf[16];
    deck_obj_t set;
    deck_obj_t wx;

    if (s_root == NULL) {
        return;
    }
    seq = deck_seq();
    if (seq == s_seq) {
        return;
    }
    s_seq = seq;

    weather_on_wifi_state((deck_wifi_state_t)hw_wifi_status());

    if (s_greet != NULL && deck_get_obj(s_id_settings, &set)) {
        char greet[DECK_GREET_LEN];
        size_t i;
        const char *src = set.attr.settings.time.greeting;

        for (i = 0; src[i] != '\0' && i + 1 < sizeof(greet); i++) {
            char c = src[i];
            if (c >= 'a' && c <= 'z') {
                c = (char)(c - 'a' + 'A');
            }
            greet[i] = c;
        }
        greet[i] = '\0';
        lv_label_set_text(s_greet, greet);
    }

    if (s_weather != NULL && deck_get_obj(s_id_weather, &wx)) {
        if (wx.attr.weather.live) {
            snprintf(buf, sizeof(buf), "+%d°", (int)wx.attr.weather.temp_c);
        } else {
            snprintf(buf, sizeof(buf), "--");
        }
        lv_label_set_text(s_weather, buf);
    }
}

static void exit_home(void)
{
    uint8_t i;

    if (s_drag_ghost != NULL) {
        lv_obj_delete(s_drag_ghost);
        s_drag_ghost = NULL;
    }
    s_is_dragging = false;
    s_drag_from = -1;
    s_drag_target = -1;
    if (s_root != NULL) {
        lv_obj_set_style_bg_opa(s_root, LV_OPA_TRANSP, 0);
        lv_obj_set_style_pad_hor(s_root, 22, 0);
    }
    ui_chrome_set_idle(false);
    s_root = NULL;
    s_greet = NULL;
    s_weather = NULL;
    s_carousel = NULL;
    for (i = 0; i < MAX_LAUNCHER_ITEMS; i++) {
        s_cell_btns[i] = NULL;
        s_cell_badges[i] = NULL;
    }
}

void scr_home_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_HOME,
        .on_entry = enter_home,
        .on_do = poll_home,
        .on_exit = exit_home,
    };
    ui_scr_reg(&ops);
}
