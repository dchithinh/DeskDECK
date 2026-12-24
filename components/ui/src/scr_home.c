#include "ui_scr.h"

#include "deck/deck.h"
#include "hal/hal.h"
#include "ui_crew_art.h"
#include "ui_home_art.h"
#include "ui_priv.h"
#include "ui_theme.h"
#include "weather/weather.h"

#include <stdio.h>
#include <time.h>

/* ---------------------------------------------------------------------------
 * Home: the ship's log. A big crew portrait (the Going Merry under full sail)
 * fills a brass-framed scene, with the ship's clock and the weather read-out
 * laid over it. Swipe right-to-left to muster the Crew (the app launcher).
 * ------------------------------------------------------------------------- */

static lv_obj_t *s_root;
static lv_obj_t *s_clock;
static lv_obj_t *s_date;
static lv_obj_t *s_temp;
static deck_id_t s_id_settings;
static deck_id_t s_id_weather;
static uint32_t s_seq;

/* swipe tracking */
static lv_point_t s_press;
static int32_t s_dx;
static bool s_pressing;

static void poll_home(void);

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
        s_pressing = true;
    } else if (code == LV_EVENT_PRESSING) {
        lv_indev_get_point(indev, &pt);
        s_dx = pt.x - s_press.x;
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        /* swipe right-to-left opens the Crew menu */
        if (s_pressing && s_dx <= -60) {
            ui_sm_post(EVENT_OPEN_CREW);
        }
        s_pressing = false;
    }
}

static void build_scene(lv_obj_t *root)
{
    lv_obj_t *mark;
    lv_obj_t *flag;
    lv_obj_t *log;
    lv_obj_t *badge;
    lv_obj_t *sun;
    lv_obj_t *label;

    /* the picture fills the whole panel, edge to edge */
    flag = lv_image_create(root);
    lv_image_set_src(flag, &ui_home_flag);
    lv_obj_set_pos(flag, 0, 0);
    lv_obj_set_clickable(flag, false);

    /* brand header, laid over the sky */
    mark = lv_image_create(root);
    lv_obj_set_floating(mark, true);
    lv_image_set_src(mark, &ui_home_logo);
    lv_obj_set_pos(mark, 16, 10);
    lv_obj_set_size(mark, 52, 52);
    lv_obj_set_clickable(mark, false);

    label = ui_label(root, "DESKDECK", &ui_font_home_brand, 0xF2D4A2);
    lv_obj_set_floating(label, true);
    lv_obj_set_pos(label, 70, 19);
    lv_obj_set_style_text_letter_space(label, 1, 0);
    label = ui_label(root, "Set sail!", &ui_font_home_title, 0xFFFBEF);
    lv_obj_set_floating(label, true);
    lv_obj_set_pos(label, 70, 33);

    label = ui_label(root, "GRAND LINE / 01", &ui_font_home_meta, 0x8A4A1E);
    lv_obj_set_floating(label, true);
    lv_obj_align(label, LV_ALIGN_TOP_RIGHT, -20, 18);
    lv_obj_set_style_text_letter_space(label, 1, 0);

    /* ship's log: a soft dark panel keeps it readable over the surf */
    log = lv_obj_create(root);
    ui_strip(log);
    lv_obj_set_floating(log, true);
    lv_obj_set_clickable(log, false);
    lv_obj_set_size(log, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(log, LV_ALIGN_BOTTOM_LEFT, 14, -14);
    lv_obj_set_style_bg_color(log, ui_col(0x0B2538), 0);
    lv_obj_set_style_bg_opa(log, (lv_opa_t)140, 0);
    lv_obj_set_style_radius(log, 13, 0);
    lv_obj_set_style_pad_hor(log, 14, 0);
    lv_obj_set_style_pad_ver(log, 9, 0);
    lv_obj_set_flex_flow(log, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(log, 1, 0);

    label = ui_label(log, "SHIP'S LOG / AT ANCHOR", &ui_font_home_meta, 0xFFF4CF);
    lv_obj_set_style_text_letter_space(label, 2, 0);
    s_clock = ui_label(log, "--:--", &ui_font_fredoka_40, 0xFFF9E6);
    s_date = ui_label(log, "", &ui_font_home_title, 0xFFF4CF);

    /* weather badge */
    badge = lv_obj_create(root);
    ui_strip(badge);
    lv_obj_set_floating(badge, true);
    lv_obj_set_clickable(badge, false);
    lv_obj_set_size(badge, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(badge, LV_ALIGN_BOTTOM_RIGHT, -14, -14);
    lv_obj_set_style_bg_color(badge, ui_col(0x164965), 0);
    lv_obj_set_style_bg_opa(badge, (lv_opa_t)224, 0);
    lv_obj_set_style_border_width(badge, 1, 0);
    lv_obj_set_style_border_color(badge, ui_col(0xEDCF87), 0);
    lv_obj_set_style_radius(badge, 11, 0);
    lv_obj_set_style_pad_hor(badge, 12, 0);
    lv_obj_set_style_pad_ver(badge, 7, 0);
    lv_obj_set_flex_flow(badge, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(badge, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(badge, 7, 0);

    sun = lv_obj_create(badge);
    ui_strip(sun);
    lv_obj_set_size(sun, 16, 16);
    lv_obj_set_style_radius(sun, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(sun, ui_col(0xF2B84B), 0);
    lv_obj_set_style_bg_opa(sun, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(sun, 2, 0);
    lv_obj_set_style_border_color(sun, ui_col(0xFFD98A), 0);

    s_temp = ui_label(badge, "--", &ui_font_fredoka_19, 0xFFF5D4);
    label = ui_label(badge, "Ho Chi Minh", &ui_font_home_meta, 0xFFF5D4);
    lv_obj_set_style_text_opa(label, (lv_opa_t)230, 0);
}

static void enter_home(lv_obj_t *root)
{
    s_root = root;
    ui_chrome_set_idle(true);
    lv_obj_set_style_pad_all(root, 0, 0);
    lv_obj_set_style_bg_color(lv_screen_active(), ui_col(0xF5ECD7), 0);
    lv_obj_set_style_bg_color(root, ui_col(0xF5ECD7), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);

    s_id_settings = deck_create(DECK_TYPE_SETTINGS, "Settings");
    s_id_weather = deck_create(DECK_TYPE_WEATHER, "Weather");

    build_scene(root);

    lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, on_root_event, LV_EVENT_ALL, NULL);

    s_seq = 0;
    poll_home();
}

static void poll_home(void)
{
    deck_obj_t wx;
    char buf[16];
    time_t now;
    struct tm *lt;

    if (s_root == NULL) {
        return;
    }

    /* clock + date from the system time (blank until the RTC is trusted) */
    now = time(NULL);
    lt = localtime(&now);
    if (lt != NULL && lt->tm_year + 1900 >= 2020) {
        if (s_clock != NULL) {
            strftime(buf, sizeof(buf), "%H:%M", lt);
            lv_label_set_text(s_clock, buf);
        }
        if (s_date != NULL) {
            strftime(buf, sizeof(buf), "%a %b %d", lt);
            lv_label_set_text(s_date, buf);
        }
    }

    if (deck_seq() == s_seq) {
        return;
    }
    s_seq = deck_seq();

    weather_on_wifi_state((deck_wifi_state_t)hw_wifi_status());

    if (s_temp != NULL && deck_get_obj(s_id_weather, &wx)) {
        if (wx.attr.weather.live) {
            snprintf(buf, sizeof(buf), "%d\xC2\xB0", (int)wx.attr.weather.temp_c);
        } else {
            snprintf(buf, sizeof(buf), "--");
        }
        lv_label_set_text(s_temp, buf);
    }
}

static void exit_home(void)
{
    if (s_root != NULL) {
        lv_obj_set_style_bg_opa(s_root, LV_OPA_TRANSP, 0);
        lv_obj_set_style_pad_hor(s_root, 22, 0);
    }
    ui_chrome_set_idle(false);
    s_root = NULL;
    s_clock = NULL;
    s_date = NULL;
    s_temp = NULL;
    s_pressing = false;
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
