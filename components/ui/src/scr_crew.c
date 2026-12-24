#include "ui_scr.h"

#include "ui_crew_art.h"
#include "ui_priv.h"
#include "ui_theme.h"

#include <stdio.h>
#include <stdlib.h>

/* ---------------------------------------------------------------------------
 * Crew screen: a coverflow of WANTED posters. One poster sits in the centre,
 * the neighbours sit faded to the sides. The ring is endless: it wraps around,
 * so there is always a poster on each side. Drag and the posters follow your
 * finger; flick hard and it coasts past several. Tap the centre poster to open
 * that app, tap a side poster to bring it in, swipe down to go home.
 * ------------------------------------------------------------------------- */

typedef struct {
    sm_event_t event;
    const char *name;
    const char *bounty;
    const lv_image_dsc_t *face;
} crew_item_t;

static const crew_item_t s_crew[] = {
    { EVENT_OPEN_FOCUS,        "Focus",    "320", &ui_crew_robin  },
    { EVENT_OPEN_WEATHER,      "Weather",  "180", &ui_crew_nami   },
    { EVENT_OPEN_SETTINGS,     "Settings", "93",  &ui_crew_franky },
    { EVENT_OPEN_CAMERA_SETUP, "Camera",   "210", &ui_crew_zoro   },
    { EVENT_OPEN_ROOM,         "Room",     "150", &ui_crew_luffy  },
    { EVENT_OPEN_MUSIC,        "Music",    "88",  &ui_crew_brook  },
};
#define CREW_COUNT ((int)(sizeof(s_crew) / sizeof(s_crew[0])))

#define POSTER_W 238
#define POSTER_H 338
#define CENTER_X 240
#define CENTER_Y 240
#define SLOT_DX  152

static lv_obj_t *s_root;
static lv_obj_t *s_posters[CREW_COUNT];
static int s_idx;
static int32_t s_track;          /* current coverflow position * 1000 */
static lv_anim_t s_slide_anim;

/* press tracking for swipe / tap */
static lv_point_t s_press;
static int32_t s_dx;
static int32_t s_dy;
static bool s_pressing;
static int32_t s_press_track;
static uint32_t s_press_tick;
static uint32_t s_follow_tick;

#define TRACK_TOTAL (CREW_COUNT * 1000)

static void layout_tracked(int32_t track_milli);

/* ---- poster -------------------------------------------------------------- */
static lv_obj_t *make_poster(lv_obj_t *parent, const crew_item_t *it)
{
    lv_obj_t *card;
    lv_obj_t *photo;
    lv_obj_t *img;
    lv_obj_t *pin;
    lv_obj_t *needle;
    lv_obj_t *head;
    lv_obj_t *gloss;
    lv_obj_t *lbl;
    char buf[32];

    card = lv_obj_create(parent);
    ui_strip(card);
    lv_obj_set_floating(card, true);
    lv_obj_set_clickable(card, false);
    lv_obj_set_size(card, POSTER_W, POSTER_H);
    lv_obj_set_style_radius(card, 5, 0);
    lv_obj_set_style_bg_color(card, ui_col(0xEAD7A8), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_grad_color(card, ui_col(0xD8BD84), 0);
    lv_obj_set_style_bg_grad_dir(card, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_border_width(card, 2, 0);
    lv_obj_set_style_border_color(card, ui_col(0x6B4F2A), 0);
    lv_obj_set_style_pad_top(card, 19, 0);
    lv_obj_set_style_pad_bottom(card, 8, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    /* scale about the poster centre so the coverflow grows/shrinks in place */
    lv_obj_set_style_transform_pivot_x(card, POSTER_W / 2, 0);
    lv_obj_set_style_transform_pivot_y(card, POSTER_H / 2, 0);

    /* push pin at the very top: a round head with a needle, tilted a little so it
       reads as a pin rather than a dot */
    pin = lv_obj_create(card);
    ui_strip(pin);
    lv_obj_set_floating(pin, true);
    lv_obj_set_clickable(pin, false);
    lv_obj_set_size(pin, 16, 18);
    lv_obj_align(pin, LV_ALIGN_TOP_MID, 0, -18);
    lv_obj_set_style_transform_pivot_x(pin, 7, 0);
    lv_obj_set_style_transform_pivot_y(pin, 5, 0);
    lv_obj_set_style_transform_rotation(pin, 200, 0);   /* 20 degrees */

    needle = lv_obj_create(pin);                         /* drawn under the head */
    ui_strip(needle);
    lv_obj_set_clickable(needle, false);
    lv_obj_set_size(needle, 2, 11);
    lv_obj_set_pos(needle, 7, 6);
    lv_obj_set_style_bg_color(needle, ui_col(0x6B5A44), 0);
    lv_obj_set_style_bg_opa(needle, LV_OPA_COVER, 0);

    head = lv_obj_create(pin);
    ui_strip(head);
    lv_obj_set_clickable(head, false);
    lv_obj_set_size(head, 12, 12);
    lv_obj_set_pos(head, 2, 0);
    lv_obj_set_style_radius(head, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(head, ui_col(0xC0392F), 0);
    lv_obj_set_style_bg_opa(head, LV_OPA_COVER, 0);

    gloss = lv_obj_create(head);                         /* little highlight */
    ui_strip(gloss);
    lv_obj_set_clickable(gloss, false);
    lv_obj_set_size(gloss, 4, 4);
    lv_obj_set_pos(gloss, 2, 2);
    lv_obj_set_style_radius(gloss, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(gloss, ui_col(0xF0938B), 0);
    lv_obj_set_style_bg_opa(gloss, LV_OPA_COVER, 0);

    lbl = ui_label(card, "WANTED", &ui_font_sg_27, 0x4A3214);
    lv_obj_set_style_text_letter_space(lbl, 3, 0);

    /* photo frame */
    photo = lv_obj_create(card);
    ui_strip(photo);
    lv_obj_set_size(photo, 196, 196);
    lv_obj_set_style_margin_top(photo, 2, 0);
    lv_obj_set_style_margin_bottom(photo, 3, 0);
    lv_obj_set_style_bg_color(photo, ui_col(0x241A0C), 0);
    lv_obj_set_style_bg_opa(photo, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(photo, 2, 0);
    lv_obj_set_style_border_color(photo, ui_col(0x4A3214), 0);
    img = lv_image_create(photo);
    lv_image_set_src(img, it->face);
    lv_obj_center(img);
    lv_obj_set_clickable(img, false);

    lbl = ui_label(card, "DEAD OR ALIVE", &ui_font_dm_bold_11, 0x5A3F1C);
    lv_obj_set_style_text_letter_space(lbl, 2, 0);

    lbl = ui_label(card, it->name, &ui_font_home_title, 0x3A2710);
    lv_obj_set_style_margin_top(lbl, 2, 0);

    snprintf(buf, sizeof(buf), "B %s,000,000", it->bounty);
    lbl = ui_label(card, buf, &ui_font_dm_bold_12, 0x4A3214);
    lv_obj_set_style_margin_top(lbl, 3, 0);

    lbl = ui_label(card, "MARINE", &ui_font_dm_bold_11, 0x7A5A2C);
    lv_obj_set_style_text_letter_space(lbl, 3, 0);
    lv_obj_set_style_text_opa(lbl, (lv_opa_t)190, 0);
    lv_obj_set_style_margin_top(lbl, 4, 0);

    return card;
}

/* ---- coverflow layout ---------------------------------------------------- */
static void layout_tracked(int32_t track_milli)
{
    int i;

    s_track = track_milli;
    for (i = 0; i < CREW_COUNT; i++) {
        lv_obj_t *p = s_posters[i];
        /* offset of this poster from the centre, in units of one slot, wrapped
           into (-half, +half] so the carousel is an endless ring */
        int32_t off_m = (int32_t)i * 1000 - track_milli;         /* *1000 */
        int32_t a_m;

        while (off_m > TRACK_TOTAL / 2) off_m -= TRACK_TOTAL;
        while (off_m <= -TRACK_TOTAL / 2) off_m += TRACK_TOTAL;
        a_m = off_m < 0 ? -off_m : off_m;
        int32_t tx;
        int32_t scale;
        lv_opa_t opa;

        if (a_m >= 1250) {
            lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        lv_obj_remove_flag(p, LV_OBJ_FLAG_HIDDEN);

        tx = (off_m * SLOT_DX) / 1000;
        /* scale: 256 at centre -> 200 (~0.78) one slot out, clamped */
        scale = 256 - (a_m * 56) / 1000;
        if (scale < 170) scale = 170;
        /* opacity: full at centre, ~0.5 one slot out, fades to 0 by two slots */
        if (a_m <= 1000) {
            opa = (lv_opa_t)(255 - (a_m * 120) / 1000);
        } else {
            opa = (lv_opa_t)(135 - ((a_m - 1000) * 135) / 250);
        }

        lv_obj_set_pos(p, CENTER_X - POSTER_W / 2 + tx, CENTER_Y - POSTER_H / 2);
        lv_obj_set_style_transform_scale(p, scale, 0);
        lv_obj_set_style_opa(p, opa, 0);
        if (a_m < 500) {
            lv_obj_move_foreground(p);
        }
    }
}

static void slide_exec_cb(void *var, int32_t v)
{
    (void)var;
    layout_tracked(v);
}

static int32_t snap_slot(int32_t v)
{
    return ((v >= 0) ? ((v + 500) / 1000) : -((-v + 500) / 1000)) * 1000;
}

static int wrap_idx(int32_t track)
{
    int i = (int)(snap_slot(track) / 1000) % CREW_COUNT;
    return i < 0 ? i + CREW_COUNT : i;
}

static void start_slide(int32_t target, uint32_t dur)
{
    lv_anim_delete(&s_track, slide_exec_cb);
    if (target == s_track) {
        return;
    }
    lv_anim_init(&s_slide_anim);
    lv_anim_set_var(&s_slide_anim, &s_track);
    lv_anim_set_exec_cb(&s_slide_anim, slide_exec_cb);
    lv_anim_set_values(&s_slide_anim, s_track, target);
    lv_anim_set_duration(&s_slide_anim, dur);
    lv_anim_set_path_cb(&s_slide_anim, lv_anim_path_ease_out);
    lv_anim_start(&s_slide_anim);
    s_idx = wrap_idx(target);
}

static void go_by(int steps)
{
    int n = steps < 0 ? -steps : steps;

    if (steps == 0) {
        return;
    }
    start_slide(snap_slot(s_track) + (int32_t)steps * 1000, 240u + (uint32_t)(n - 1) * 70u);
}

/* ---- gestures ------------------------------------------------------------ */
static void on_root_event(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_indev_t *indev = lv_indev_active();
    lv_point_t pt;

    if (indev == NULL) {
        return;
    }
    if (code == LV_EVENT_PRESSED) {
        lv_indev_get_point(indev, &s_press);
        s_dx = 0;
        s_dy = 0;
        s_pressing = true;
        s_press_track = s_track;
        s_press_tick = lv_tick_get();
        s_follow_tick = 0;
        lv_anim_delete(&s_track, slide_exec_cb);   /* catch it mid-flight */
    } else if (code == LV_EVENT_PRESSING) {
        lv_indev_get_point(indev, &pt);
        s_dx = pt.x - s_press.x;
        s_dy = pt.y - s_press.y;
        if ((s_dx < 0 ? -s_dx : s_dx) > (s_dy < 0 ? -s_dy : s_dy) &&
                lv_tick_elaps(s_follow_tick) >= 33u) {
            /* the posters follow the finger, at most 30 times a second: a full-width
               redraw is slow on the panel, so queued-up moves would only add lag */
            s_follow_tick = lv_tick_get();
            layout_tracked(s_press_track - (s_dx * 1000) / SLOT_DX);
        }
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        int32_t adx;
        int32_t ady;
        uint32_t dt;
        int extra = 0;

        if (!s_pressing) {
            return;
        }
        s_pressing = false;
        adx = s_dx < 0 ? -s_dx : s_dx;
        ady = s_dy < 0 ? -s_dy : s_dy;

        if (ady > 60 && ady > adx * 2) {
            ui_sm_post(EVENT_OPEN_HOME);           /* swipe down (or up) -> home */
            return;
        }
        if (adx < 14 && ady < 14) {
            int32_t x = s_press.x;                 /* a tap */
            if (x > CENTER_X - 72 && x < CENTER_X + 72) {
                ui_sm_post(s_crew[s_idx].event);
            } else if (x <= CENTER_X - 72) {
                go_by(-1);
            } else {
                go_by(1);
            }
            return;
        }

        /* a flick coasts on past several posters; a slow drag just settles */
        dt = lv_tick_elaps(s_press_tick);
        if (dt > 0) {
            int32_t v = (adx * 1000) / (int32_t)dt;        /* pixels per second */
            extra = (int)(v / 1100);
            if (extra > CREW_COUNT - 1) {
                extra = CREW_COUNT - 1;
            }
        }
        start_slide(snap_slot(s_track + (int32_t)(s_dx < 0 ? extra : -extra) * 1000),
                    240u + (uint32_t)extra * 60u);
    }
}

/* ---- screen lifecycle ---------------------------------------------------- */
static void enter_crew(lv_obj_t *root)
{
    int i;

    s_root = root;
    ui_chrome_set_idle(true);
    lv_obj_set_style_pad_all(root, 0, 0);
    lv_obj_set_style_bg_color(lv_screen_active(), ui_col(0xF5ECD7), 0);
    lv_obj_set_style_bg_color(root, ui_col(0xF5ECD7), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);

    for (i = 0; i < CREW_COUNT; i++) {
        s_posters[i] = make_poster(root, &s_crew[i]);
    }

    s_idx = 0;
    s_track = 0;
    layout_tracked(0);

    lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, on_root_event, LV_EVENT_ALL, NULL);
}

static void exit_crew(void)
{
    lv_anim_delete(&s_track, slide_exec_cb);
    if (s_root != NULL) {
        lv_obj_set_style_bg_opa(s_root, LV_OPA_TRANSP, 0);
        lv_obj_set_style_pad_hor(s_root, 22, 0);
    }
    ui_chrome_set_idle(false);
    s_root = NULL;
    s_pressing = false;
    for (int i = 0; i < CREW_COUNT; i++) {
        s_posters[i] = NULL;
    }
}

void scr_crew_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_CREW,
        .on_entry = enter_crew,
        .on_do = NULL,
        .on_exit = exit_crew,
    };
    ui_scr_reg(&ops);
}
