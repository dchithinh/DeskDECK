#include "scr_weather.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_scr.h"
#include "ui_sm.h"
#include "ui_theme.h"
#include "ui_weather_art.h"
#include "weather/weather.h"

#include "esp_log.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Weather "Lookout" (figma WeatherForecastView) and the City screen (figma weather-settings).
   Original artwork: a cel-shaded sky and sea with our fox-figurehead ship, outlined clouds,
   rain streaks and lightning, a brass barometer, ink-outlined gauge chips and the 7-day
   forecast as parchment flags on a rope. Everything is placed at the figma pixel positions
   (480x480, no status bar). The artwork is pre-rendered (ui_weather_art.c); the moving parts
   run on one 15 fps timer. */

#define WX_INK 0x142536
#define WX_FPS_MS 66
#define WX_DAYS DECK_WEATHER_DAYS

typedef enum {
    LOOK_SUN = 0,
    LOOK_CLOUD,
    LOOK_RAIN,
    LOOK_STORM,
    LOOK_SNOW,
    LOOK_NONE, /* no city set */
} wx_look_t;

static deck_id_t s_id;

/* ---- weather screen state --------------------------------------------------------------- */
typedef struct {
    lv_obj_t *root;
    lv_obj_t *band[4];
    lv_obj_t *sun;
    lv_obj_t *moon;
    lv_obj_t *star[6];
    lv_obj_t *cloud[3];
    lv_obj_t *wave_fill[2];
    lv_obj_t *wave_line[2];
    lv_obj_t *ship;
    lv_obj_t *rain[2];
    lv_obj_t *flash;
    lv_obj_t *city[10]; /* 9 ink copies (outline + shadow) then the fill on top */
    lv_obj_t *meta_pill;
    lv_obj_t *meta;
    lv_obj_t *temp_row;
    lv_obj_t *stat[3];
    lv_obj_t *needle;
    lv_obj_t *flag[WX_DAYS];
    lv_obj_t *flag_bg[WX_DAYS];
    lv_obj_t *flag_ico[WX_DAYS];
    lv_obj_t *flag_name[WX_DAYS];
    lv_obj_t *flag_hi[WX_DAYS];
    lv_obj_t *flag_lo[WX_DAYS];
    lv_timer_t *timer;
    uint32_t paint_seq;
    wx_look_t look;
    bool night;
    int8_t sel;       /* selected Monday-first slot, -1 = today */
    int8_t today;
    int32_t needle_deg10;
    bool needle_shown;
} wx_t;

static wx_t W;

/* ---- city screen state ------------------------------------------------------------------ */
static lv_obj_t *s_ta;
static lv_obj_t *s_kb;
static lv_obj_t *s_go;
static lv_obj_t *s_port;
static lv_obj_t *s_results;
static lv_obj_t *s_hits;
static lv_obj_t *s_city_sea;
static lv_obj_t *s_city_deco[3];
static lv_obj_t *s_compass;
static lv_timer_t *s_city_timer;
static uint32_t s_geo_seen;

/* ---- small helpers ---------------------------------------------------------------------- */
static void format_temp(char *buf, size_t cap, bool live, int16_t t)
{
    if (!live) {
        snprintf(buf, cap, "--");
        return;
    }
    if (t >= 0) {
        snprintf(buf, cap, "+%d°", (int)t);
    } else {
        snprintf(buf, cap, "%d°", (int)t);
    }
}

static int weekday_sun0(uint32_t key)
{
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    int y = (int)(key / 10000u);
    int m = (int)((key / 100u) % 100u);
    int d = (int)(key % 100u);
    int w;

    if (y < 1900 || m < 1 || m > 12 || d < 1 || d > 31) {
        return -1;
    }
    if (m < 3) {
        y -= 1;
    }
    w = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
    if (w < 0) {
        w += 7;
    }
    return w;
}

static int monday_slot(int sun0)
{
    if (sun0 < 0) {
        return -1;
    }
    return (sun0 + 6) % 7;
}

static const char *const k_full_mon[7] = {
    "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"
};
static const char *const k_short_mon[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };

static void on_back_home(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_HOME);
}

static void on_open_settings(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_WEATHER_SETTINGS);
}

static void on_back_weather(lv_event_t *e)
{
    (void)e;
    ui_sm_post(EVENT_OPEN_WEATHER);
}

static lv_obj_t *box_at(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h)
{
    lv_obj_t *o = lv_obj_create(parent);

    ui_strip(o);
    lv_obj_set_clickable(o, false);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    return o;
}

static lv_obj_t *img_at(lv_obj_t *parent, const lv_image_dsc_t *src, int32_t x, int32_t y)
{
    lv_obj_t *img = lv_image_create(parent);

    lv_obj_set_clickable(img, false);
    lv_image_set_src(img, src);
    lv_obj_set_pos(img, x, y);
    return img;
}

static lv_obj_t *mask_at(lv_obj_t *parent, const lv_image_dsc_t *src, int32_t x, int32_t y, uint32_t col)
{
    lv_obj_t *img = img_at(parent, src, x, y);

    lv_obj_set_style_image_recolor(img, ui_col(col), 0);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    return img;
}

/* figma "border: 3px solid ink; box-shadow: 3px 3px 0 ink" */
static void ink_edge(lv_obj_t *o, int32_t border, int32_t shadow)
{
    lv_obj_set_style_border_width(o, border, 0);
    lv_obj_set_style_border_color(o, ui_col(WX_INK), 0);
    lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
    if (shadow > 0) {
        lv_obj_set_style_shadow_width(o, 1, 0);
        lv_obj_set_style_shadow_spread(o, 0, 0);
        lv_obj_set_style_shadow_offset_x(o, shadow, 0);
        lv_obj_set_style_shadow_offset_y(o, shadow, 0);
        lv_obj_set_style_shadow_color(o, ui_col(WX_INK), 0);
        lv_obj_set_style_shadow_opa(o, LV_OPA_COVER, 0);
    }
}

static void vgrad(lv_obj_t *o, uint32_t top, uint32_t bottom)
{
    lv_obj_set_style_bg_color(o, ui_col(top), 0);
    lv_obj_set_style_bg_grad_color(o, ui_col(bottom), 0);
    lv_obj_set_style_bg_grad_dir(o, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
}

/* Full-screen, padding-free stage for the absolutely placed figma layout. */
static void stage_root(lv_obj_t *root, uint32_t screen_col)
{
    lv_obj_set_style_bg_color(lv_screen_active(), ui_col(screen_col), 0);
    ui_chrome_set_idle(true);
    lv_obj_set_style_pad_all(root, 0, 0);
    lv_obj_set_layout(root, LV_LAYOUT_NONE);
}

static void stage_root_exit(void)
{
    lv_obj_t *root = ui_content();

    ui_chrome_set_idle(false);
    if (root != NULL) {
        lv_obj_set_style_pad_hor(root, 22, 0);
        lv_obj_set_layout(root, LV_LAYOUT_FLEX);
        lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    }
}

/* Outlined text (figma -webkit-text-stroke + text-shadow): ink copies of the label around it
   and one behind it, the fill label on top. */
static void outline_label(lv_obj_t *parent, lv_obj_t **labs, const lv_font_t *font, uint32_t fill,
                          int32_t x, int32_t y, int32_t max_w)
{
    static const int8_t off[9][2] = {
        { 3, 3 }, { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 }
    };
    uint8_t i;

    for (i = 0; i < 10; i++) {
        lv_obj_t *lab = ui_label(parent, "", font, i < 9 ? WX_INK : fill);

        lv_obj_set_style_text_letter_space(lab, -1, 0);
        lv_label_set_long_mode(lab, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_style_max_width(lab, max_w, 0);
        lv_obj_set_pos(lab, x + (i < 9 ? off[i][0] : 0), y + (i < 9 ? off[i][1] : 0));
        labs[i] = lab;
    }
}

static void outline_set_text(lv_obj_t **labs, const char *text)
{
    uint8_t i;

    for (i = 0; i < 10; i++) {
        if (labs[i] != NULL) {
            lv_label_set_text(labs[i], text);
        }
    }
}

/* ---- scene colours per look (figma bold pass) -------------------------------------------- */
typedef struct {
    uint32_t c[7]; /* gradient stops at 0, 34, 34.2, 63, 63.2, 82, 100 % */
} wx_sky_t;

static const wx_sky_t k_sky[] = {
    [LOOK_SUN] = { { 0x2F8FE0, 0x4AA5EA, 0x7CC3F2, 0x9ED7F7, 0x1E8FD0, 0x126AA8, 0x0D5A92 } },
    [LOOK_CLOUD] = { { 0x4F8FC2, 0x6AA3CF, 0x8DBBDD, 0xB3D3EA, 0x2A83B8, 0x18649A, 0x10527F } },
    [LOOK_RAIN] = { { 0x34597A, 0x426B8C, 0x56809F, 0x7396B0, 0x1F5F84, 0x164A6A, 0x0F3A55 } },
    [LOOK_STORM] = { { 0x1D2840, 0x263454, 0x2F4066, 0x46597C, 0x18405E, 0x10304A, 0x0A2338 } },
    [LOOK_SNOW] = { { 0x7FA9CF, 0x95BADA, 0xB0CDE6, 0xD5E6F3, 0x4B8FBD, 0x35749F, 0x285E86 } },
};
static const wx_sky_t k_sky_night = { { 0x08142B, 0x0E1F3F, 0x14294F, 0x1D3863, 0x0C3250, 0x08243C, 0x051829 } };

static void paint_scene(wx_look_t look, bool night)
{
    const wx_sky_t *sky;
    bool wet = look == LOOK_RAIN || look == LOOK_STORM;
    uint8_t tint;
    uint8_t i;

    W.look = look;
    W.night = night;
    if (W.band[0] == NULL) {
        return;
    }
    if (look == LOOK_NONE) {
        /* figma [data-kind="none"]: 0..63 % sky, 63.2..100 % sea */
        vgrad(W.band[0], 0x5B8FB8, 0x78A8CC);
        lv_obj_set_size(W.band[0], 480, 303);
        lv_obj_set_hidden(W.band[1], true);
        vgrad(W.band[2], 0x2C7AA8, 0x1B5E88);
        lv_obj_set_pos(W.band[2], 0, 303);
        lv_obj_set_size(W.band[2], 480, 177);
        lv_obj_set_hidden(W.band[3], true);
    } else {
        sky = night ? &k_sky_night : &k_sky[look];
        lv_obj_set_size(W.band[0], 480, 164);
        vgrad(W.band[0], sky->c[0], sky->c[1]);
        lv_obj_set_hidden(W.band[1], false);
        vgrad(W.band[1], sky->c[2], sky->c[3]);
        lv_obj_set_pos(W.band[2], 0, 303);
        lv_obj_set_size(W.band[2], 480, 91);
        vgrad(W.band[2], sky->c[4], sky->c[5]);
        lv_obj_set_hidden(W.band[3], false);
        vgrad(W.band[3], sky->c[5], sky->c[6]);
    }
    lv_obj_set_style_bg_color(lv_screen_active(), lv_obj_get_style_bg_color(W.band[0], 0), 0);

    lv_obj_set_hidden(W.sun, wet || look == LOOK_NONE || night);
    lv_obj_set_hidden(W.moon, !night);
    for (i = 0; i < 6; i++) {
        lv_obj_set_hidden(W.star[i], !night);
    }
    tint = night ? UI_WX_CLOUD_NIGHT : look == LOOK_STORM ? UI_WX_CLOUD_STORM
         : look == LOOK_RAIN ? UI_WX_CLOUD_RAIN : UI_WX_CLOUD_DAY;
    for (i = 0; i < 3; i++) {
        lv_image_set_src(W.cloud[i], ui_wx_clouds[i][tint]);
        lv_obj_set_hidden(W.cloud[i], look == LOOK_SUN && i < 2);
    }
    {
        uint32_t back = 0x3AA6E0;
        uint32_t front = 0x126AA8;

        if (wet) {
            back = 0x2A6F98;
            front = 0x174F73;
        }
        if (night) {
            back = 0x1C4A70;
            front = 0x0E3351;
        }
        lv_obj_set_style_image_recolor(W.wave_fill[0], ui_col(back), 0);
        lv_obj_set_style_image_recolor(W.wave_fill[1], ui_col(front), 0);
    }
    lv_obj_set_style_image_opa(W.ship, look == LOOK_NONE ? (lv_opa_t)217 : LV_OPA_COVER, 0);
    /* rain streaks (or snow flakes) in two depth layers */
    for (i = 0; i < 2; i++) {
        bool show = wet || look == LOOK_SNOW;

        lv_obj_set_hidden(W.rain[i], !show);
        if (!show) {
            continue;
        }
        if (look == LOOK_SNOW) {
            lv_image_set_src(W.rain[i], i == 0 ? &ui_wx_snow_a : &ui_wx_snow_b);
            lv_obj_set_style_image_recolor(W.rain[i], ui_col(0xFFFFFF), 0);
            lv_obj_set_style_image_opa(W.rain[i], i == 0 ? (lv_opa_t)112 : (lv_opa_t)184, 0);
        } else {
            lv_image_set_src(W.rain[i], i == 0 ? &ui_wx_rain_a : &ui_wx_rain_b);
            lv_obj_set_style_image_recolor(W.rain[i], ui_col(i == 0 ? 0xDCEEFF : 0xF3F9FF), 0);
            lv_obj_set_style_image_opa(W.rain[i], i == 0 ? (lv_opa_t)128
                                                         : look == LOOK_RAIN ? (lv_opa_t)179 : (lv_opa_t)230, 0);
        }
    }
    lv_obj_set_hidden(W.flash, look != LOOK_STORM);
    lv_obj_set_style_bg_opa(W.flash, LV_OPA_TRANSP, 0);
}

/* ---- the moving parts (one timer) -------------------------------------------------------- */
static int32_t tri26(uint32_t t, uint32_t period, bool reverse)
{
    uint32_t ph = t % (2 * period);
    int32_t v = (int32_t)(ph < period ? ph : 2 * period - ph);

    v = (26 * v) / (int32_t)period;
    return reverse ? 26 - v : v;
}

static float ease_cos(uint32_t t, uint32_t period)
{
    /* 0 -> 1 -> 0 over one period, eased in and out */
    return 0.5f - 0.5f * cosf(6.2831853f * (float)(t % period) / (float)period);
}

static void wx_tick(lv_timer_t *timer)
{
    uint32_t t = lv_tick_get();
    bool storm = W.look == LOOK_STORM;
    uint8_t i;

    (void)timer;
    if (W.root == NULL) {
        return;
    }
    /* clouds drift (figma sunny-drift 26px, 16 / 22 / 19 s, c2 reversed) */
    lv_obj_set_style_translate_x(W.cloud[0], tri26(t, 16000, false), 0);
    lv_obj_set_style_translate_x(W.cloud[1], tri26(t, 22000, true), 0);
    lv_obj_set_style_translate_x(W.cloud[2], tri26(t, 19000, false), 0);
    /* waves sway 20px (3 s, 2.4 s reversed) */
    {
        int32_t b = (int32_t)(20.0f * ease_cos(t, 6000));
        int32_t f = 20 - (int32_t)(20.0f * ease_cos(t, 4800));

        lv_obj_set_style_translate_x(W.wave_fill[0], b, 0);
        lv_obj_set_style_translate_x(W.wave_line[0], b, 0);
        lv_obj_set_style_translate_x(W.wave_fill[1], f, 0);
        lv_obj_set_style_translate_x(W.wave_line[1], f, 0);
    }
    /* the ship rocks (2.4 s; a storm throws it about every 1.2 s) */
    {
        float s = ease_cos(t, storm ? 1200 : 2400);
        int32_t y = storm ? (int32_t)(-2.0f + 8.0f * s) : (int32_t)(4.0f * s);
        int32_t rot = storm ? (int32_t)(-90.0f + 170.0f * s) : (int32_t)(-30.0f + 60.0f * s);

        lv_obj_set_style_translate_y(W.ship, y, 0);
        lv_image_set_rotation(W.ship, rot);
    }
    if (W.night) {
        lv_opa_t o = (lv_opa_t)(255.0f - 166.0f * ease_cos(t, 3000));

        for (i = 0; i < 6; i++) {
            lv_obj_set_style_opa(W.star[i], o, 0);
        }
    }
    /* rain falls 12 degrees off vertical: one loop moves (-64, 300) = whole tiles */
    if (!lv_obj_is_hidden(W.rain[0])) {
        for (i = 0; i < 2; i++) {
            int32_t d;
            int32_t th = (int32_t)(i == 0 ? (W.look == LOOK_SNOW ? 30 : 75) : (W.look == LOOK_SNOW ? 40 : 150));

            if (W.look == LOOK_SNOW) {
                d = (int32_t)((t * 20u / 1000u) % (uint32_t)th);
                lv_image_set_offset_x(W.rain[i], 0);
                lv_image_set_offset_y(W.rain[i], d);
            } else {
                uint32_t speed = i == 0 ? (storm ? 187u : 136u) : (storm ? 357u : 250u);

                d = (int32_t)((t * speed / 1000u) % 300u);
                lv_image_set_offset_y(W.rain[i], d % th);
                lv_image_set_offset_x(W.rain[i], -((d * 64) / 300) % 64);
            }
        }
    }
    /* lightning: two quick flashes every 5 s */
    if (storm) {
        uint32_t ph = t % 5000u;
        lv_opa_t o = ph >= 4350u && ph < 4450u ? (lv_opa_t)140 : ph >= 4450u && ph < 4500u ? (lv_opa_t)76 : LV_OPA_TRANSP;

        if (lv_obj_get_style_bg_opa(W.flash, 0) != o) {
            lv_obj_set_style_bg_opa(W.flash, o, 0);
        }
        if (W.needle != NULL && W.needle_shown) {
            lv_obj_set_style_translate_x(W.needle, ((t / 350u) & 1u) ? 1 : -1, 0);
        }
    }
    /* flags flap on the rope (2.6 s, storm 1.1 s; every 2nd -0.7 s, every 3rd -1.4 s) */
    for (i = 0; i < WX_DAYS; i++) {
        uint32_t period = storm ? 1100u : 2600u;
        uint32_t lead = (i + 1) % 3 == 0 ? 1400u : (i + 1) % 2 == 0 ? 700u : 0u;
        float s = ease_cos(t + lead, period);

        if (W.flag[i] != NULL) {
            lv_obj_set_style_transform_rotation(W.flag[i], (int32_t)(-25.0f + 50.0f * s), 0);
        }
    }
}

/* ---- barometer needle ------------------------------------------------------------------- */
static void needle_rot_cb(void *var, int32_t v)
{
    W.needle_deg10 = v;
    lv_image_set_rotation(var, v);
}

static void needle_to(int32_t deg10, bool shown)
{
    lv_anim_t a;

    if (W.needle == NULL) {
        return;
    }
    W.needle_shown = shown;
    lv_obj_set_hidden(W.needle, !shown);
    if (!shown) {
        return;
    }
    lv_anim_delete(W.needle, needle_rot_cb);
    lv_obj_set_style_translate_x(W.needle, 0, 0);
    lv_anim_init(&a);
    lv_anim_set_var(&a, W.needle);
    lv_anim_set_values(&a, W.needle_deg10, deg10);
    lv_anim_set_duration(&a, 800);
    lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
    lv_anim_set_exec_cb(&a, needle_rot_cb);
    lv_anim_start(&a);
}

static int32_t needle_for(weather_kind_t kind)
{
    switch (kind) {
    case WEATHER_KIND_STORM: return -560;
    case WEATHER_KIND_RAIN:
    case WEATHER_KIND_SNOW: return -280;
    case WEATHER_KIND_SUN: return 560;
    case WEATHER_KIND_CLOUD:
    default: return 0;
    }
}

/* ---- big outlined temperature (glyph images) -------------------------------------------- */
static void set_temp_text(const char *txt)
{
    const char *p;

    if (W.temp_row == NULL) {
        return;
    }
    lv_obj_clean(W.temp_row);
    for (p = txt; *p != '\0'; p++) {
        char ch = *p;
        const lv_image_dsc_t *g;

        if ((unsigned char)ch == 0xC2 && (unsigned char)p[1] == 0xB0) {
            ch = (char)0xB0; /* UTF-8 degree sign */
            p++;
        }
        g = ui_wx_temp_glyph(ch);
        if (g != NULL) {
            lv_obj_t *img = lv_image_create(W.temp_row);

            lv_obj_set_clickable(img, false);
            lv_image_set_src(img, g);
        }
    }
    lv_obj_update_layout(W.temp_row);
    lv_obj_set_style_transform_pivot_x(W.temp_row, lv_obj_get_width(W.temp_row) / 2, 0);
    lv_obj_set_style_transform_pivot_y(W.temp_row, 34, 0);
}

/* ---- paint from the weather object ------------------------------------------------------ */
static wx_look_t look_for(weather_kind_t kind)
{
    switch (kind) {
    case WEATHER_KIND_SUN: return LOOK_SUN;
    case WEATHER_KIND_RAIN: return LOOK_RAIN;
    case WEATHER_KIND_STORM: return LOOK_STORM;
    case WEATHER_KIND_SNOW: return LOOK_SNOW;
    case WEATHER_KIND_CLOUD:
    default: return LOOK_CLOUD;
    }
}

static void paint_weather(void)
{
    deck_obj_t o;
    char buf[64];
    int8_t src[WX_DAYS];
    bool live;
    bool placed;
    int sel;
    int di;
    weather_kind_t kind = WEATHER_KIND_CLOUD;
    uint8_t i;

    if (W.root == NULL || !deck_get_obj(s_id, &o)) {
        return;
    }
    live = o.attr.weather.live;
    placed = o.attr.weather.place[0] != '\0';
    W.today = (int8_t)monday_slot(weekday_sun0(deck_focus_date_key(time(NULL))));

    /* forecast days into Monday-first slots */
    for (i = 0; i < WX_DAYS; i++) {
        src[i] = -1;
    }
    if (live) {
        for (i = 0; i < WX_DAYS; i++) {
            int slot = monday_slot(weekday_sun0(o.attr.weather.days[i].date_key));

            if (slot >= 0 && slot < WX_DAYS && src[slot] < 0) {
                src[slot] = (int8_t)i;
            }
        }
    }
    sel = W.sel >= 0 ? W.sel : W.today;
    di = (sel >= 0 && sel < WX_DAYS) ? src[sel] : -1;
    if (live) {
        kind = weather_kind_from_code(di >= 0 ? o.attr.weather.days[di].code : o.attr.weather.code);
        if (W.sel < 0 || W.sel == W.today) {
            kind = weather_kind_from_code(o.attr.weather.code);
        }
    }

    outline_set_text(W.city, placed ? o.attr.weather.place : "No city set");
    if (!placed) {
        snprintf(buf, sizeof(buf), "Open Settings to set a city");
    } else if (!live) {
        snprintf(buf, sizeof(buf), "--");
    } else {
        snprintf(buf, sizeof(buf), "%s - %s", sel >= 0 ? k_full_mon[sel] : "--", weather_kind_label(kind));
    }
    lv_label_set_text(W.meta, buf);
    lv_obj_update_layout(W.meta_pill);
    lv_obj_set_style_transform_pivot_x(W.meta_pill, lv_obj_get_width(W.meta_pill) / 2, 0);

    if (live && (W.sel < 0 || W.sel == W.today || di < 0)) {
        format_temp(buf, sizeof(buf), true, o.attr.weather.temp_c);
    } else {
        format_temp(buf, sizeof(buf), live && di >= 0, di >= 0 ? o.attr.weather.days[di].high_c : 0);
    }
    set_temp_text(buf);

    if (live) {
        snprintf(buf, sizeof(buf), "%u%%", (unsigned)o.attr.weather.humidity);
        lv_label_set_text(W.stat[0], buf);
        snprintf(buf, sizeof(buf), "%u km/h", (unsigned)o.attr.weather.wind_kmh);
        lv_label_set_text(W.stat[1], buf);
        snprintf(buf, sizeof(buf), "Feels %d°", (int)o.attr.weather.feels_c);
        lv_label_set_text(W.stat[2], buf);
    } else {
        lv_label_set_text(W.stat[0], "--");
        lv_label_set_text(W.stat[1], "--");
        lv_label_set_text(W.stat[2], "Feels --");
    }

    paint_scene(!placed ? LOOK_NONE : !live ? LOOK_CLOUD : look_for(kind),
                live && !o.attr.weather.is_day && (W.sel < 0 || W.sel == W.today));
    needle_to(needle_for(kind), live && placed);

    for (i = 0; i < WX_DAYS; i++) {
        int d = src[i];
        bool day_live = live && d >= 0;
        bool today = (int)i == W.today;

        lv_image_set_src(W.flag_bg[i], today ? &ui_wx_flag_today : &ui_wx_flag);
        lv_label_set_text(W.flag_name[i], k_short_mon[i]);
        lv_obj_set_style_text_color(W.flag_name[i], ui_col(today ? COL_V_CORAL_DK : COL_V_RUST), 0);
        lv_image_set_src(W.flag_ico[i],
                         ui_weather_kind_icon(day_live ? weather_kind_from_code(o.attr.weather.days[d].code)
                                                       : WEATHER_KIND_CLOUD, day_live));
        format_temp(buf, sizeof(buf), day_live, day_live ? o.attr.weather.days[d].high_c : 0);
        lv_label_set_text(W.flag_hi[i], buf);
        if (day_live) {
            snprintf(buf, sizeof(buf), "%d°", (int)o.attr.weather.days[d].low_c);
        } else {
            snprintf(buf, sizeof(buf), "--");
        }
        lv_label_set_text(W.flag_lo[i], buf);
    }
}

static void on_flag(lv_event_t *e)
{
    W.sel = (int8_t)(intptr_t)lv_event_get_user_data(e);
    paint_weather();
}

/* ---- build ------------------------------------------------------------------------------ */
static lv_obj_t *stat_chip(lv_obj_t *parent, int32_t y, const lv_image_dsc_t *ico, lv_obj_t **value)
{
    lv_obj_t *chip = box_at(parent, 22, y, 150, 38);
    lv_obj_t *disc;
    lv_obj_t *img;

    lv_obj_set_style_radius(chip, LV_RADIUS_CIRCLE, 0);
    vgrad(chip, 0xFFFFFF, 0xE5F2FB);
    ink_edge(chip, 3, 3);
    disc = box_at(chip, 6, 5, 22, 22);
    lv_obj_set_style_radius(disc, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(disc, ui_col(0xFFD84A), 0);
    lv_obj_set_style_bg_opa(disc, LV_OPA_COVER, 0);
    ink_edge(disc, 2, 0);
    img = ui_icon(disc, ico, 14, WX_INK);
    lv_obj_center(img);
    *value = ui_label(chip, "--", &ui_font_fredoka_13, WX_INK);
    lv_obj_set_style_text_line_space(*value, 0, 0);
    lv_obj_align(*value, LV_ALIGN_LEFT_MID, 33, 0);
    return chip;
}

static void enter_weather(lv_obj_t *root)
{
    bool idle = ui_sm_state() == STATE_IDLE_WEATHER;
    int32_t dy_top = idle ? -41 : 0;
    int32_t dy_mid = idle ? -21 : 0;
    static const int16_t star_xy[6][2] = {
        { 38, 121 }, { 110, 203 }, { 182, 97 }, { 274, 166 }, { 346, 84 }, { 437, 142 }
    };
    static const int16_t cloud_xy[3][2] = { { 250, 150 }, { 162, 201 }, { 4, 138 } };
    lv_obj_t *o;
    uint8_t i;

    memset(&W, 0, sizeof(W));
    W.sel = -1;
    W.today = -1;
    s_id = deck_create(DECK_TYPE_WEATHER, "Weather");
    W.root = root;
    stage_root(root, 0x2F8FE0);

    /* sky and sea (figma: 4 gradient bands; the 0.2 % steps are the horizon lines) */
    W.band[0] = box_at(root, 0, 0, 480, 164);
    W.band[1] = box_at(root, 0, 164, 480, 139);
    W.band[2] = box_at(root, 0, 303, 480, 91);
    W.band[3] = box_at(root, 0, 394, 480, 86);

    for (i = 0; i < 6; i++) {
        W.star[i] = box_at(root, star_xy[i][0], star_xy[i][1], 4, 4);
        lv_obj_set_style_radius(W.star[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(W.star[i], ui_col(0xFFF6D6), 0);
        lv_obj_set_style_bg_opa(W.star[i], LV_OPA_COVER, 0);
    }
    W.sun = img_at(root, &ui_wx_sun, 170, 92);
    W.moon = img_at(root, &ui_wx_moon, 188, 108);
    for (i = 0; i < 3; i++) {
        W.cloud[i] = img_at(root, ui_wx_clouds[i][UI_WX_CLOUD_DAY], cloud_xy[i][0] - ui_wx_cloud_org[i][0],
                            cloud_xy[i][1] - ui_wx_cloud_org[i][1]);
    }
    lv_obj_set_style_image_opa(W.cloud[2], (lv_opa_t)230, 0);
    W.wave_fill[0] = mask_at(root, &ui_wx_wave_back_fill, -24, 293, 0x3AA6E0);
    W.wave_line[0] = mask_at(root, &ui_wx_wave_back_line, -24, 293, WX_INK);
    W.ship = img_at(root, &ui_wx_ship, 186, 249);
    lv_image_set_pivot(W.ship, 48, 64);
    lv_image_set_antialias(W.ship, true);
    W.wave_fill[1] = mask_at(root, &ui_wx_wave_front_fill, -24, 312, 0x126AA8);
    W.wave_line[1] = mask_at(root, &ui_wx_wave_front_line, -24, 312, WX_INK);
    for (i = 0; i < 2; i++) {
        W.rain[i] = mask_at(root, &ui_wx_rain_a, 0, 0, 0xFFFFFF);
        lv_obj_set_size(W.rain[i], 480, 356);
        lv_image_set_inner_align(W.rain[i], LV_IMAGE_ALIGN_TILE);
        lv_obj_set_hidden(W.rain[i], true);
    }
    W.flash = box_at(root, 0, 0, 480, 480);
    lv_obj_set_style_bg_color(W.flash, ui_col(0xFFFBE6), 0);
    lv_obj_set_hidden(W.flash, true);

    if (!idle) {
        lv_obj_t *bar = ui_title_bar_lookout(root, "LOOKOUT", "Weather", on_back_home, on_open_settings, false);

        lv_obj_set_size(bar, 436, 56);
        lv_obj_set_pos(bar, 22, 16);
    }

    /* hero: outlined city name, condition pill, big temperature */
    outline_label(root, W.city, &ui_font_fredoka_24, 0xFFF8E6, 22, 76 + dy_top, 290);
    W.meta_pill = box_at(root, 22, 104 + dy_top, LV_SIZE_CONTENT, 28);
    lv_obj_set_style_pad_hor(W.meta_pill, 10, 0);
    lv_obj_set_style_radius(W.meta_pill, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(W.meta_pill, ui_col(0xFFD84A), 0);
    lv_obj_set_style_bg_opa(W.meta_pill, LV_OPA_COVER, 0);
    ink_edge(W.meta_pill, 3, 3);
    lv_obj_set_style_transform_rotation(W.meta_pill, -20, 0);
    lv_obj_set_style_transform_pivot_y(W.meta_pill, 14, 0);
    W.meta = ui_label(W.meta_pill, "--", &ui_font_fredoka_11, WX_INK);
    lv_obj_set_style_text_line_space(W.meta, 0, 0);
    lv_obj_center(W.meta);

    W.temp_row = lv_obj_create(root);
    ui_strip(W.temp_row);
    lv_obj_set_clickable(W.temp_row, false);
    lv_obj_set_size(W.temp_row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(W.temp_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(W.temp_row, -(UI_WX_TEMP_MARGIN_L + UI_WX_TEMP_MARGIN_R + 1), 0);
    lv_obj_set_overflow_visible(W.temp_row, true);
    lv_obj_align(W.temp_row, LV_ALIGN_TOP_RIGHT, -(480 - 460 - UI_WX_TEMP_MARGIN_R), 69 + dy_top);
    lv_obj_set_style_transform_rotation(W.temp_row, -30, 0);

    /* gauge chips and the barometer */
    stat_chip(root, 177 + dy_mid, &ui_ico_droplet, &W.stat[0]);
    stat_chip(root, 222 + dy_mid, &ui_ico_wind, &W.stat[1]);
    stat_chip(root, 267 + dy_mid, &ui_ico_thermometer, &W.stat[2]);
    (void)img_at(root, &ui_wx_baro_face, 308, 166 + dy_mid);
    W.needle = img_at(root, &ui_wx_baro_needle, 308 + 68, 166 + dy_mid + 28);
    lv_image_set_pivot(W.needle, 7, 47);
    lv_image_set_antialias(W.needle, true);
    lv_obj_set_hidden(W.needle, true);
    (void)img_at(root, &ui_wx_baro_over, 308, 166 + dy_mid);

    /* the 7-day forecast: parchment flags hanging from a rope */
    for (i = 0; i < WX_DAYS; i++) {
        lv_obj_t *f = box_at(root, 22 + 63 * (int32_t)i, 356, 57, 112);

        lv_obj_set_clickable(f, true);
        lv_obj_set_style_transform_pivot_x(f, 28, 0);
        lv_obj_set_style_transform_pivot_y(f, 0, 0);
        lv_obj_add_event_cb(f, on_flag, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);
        W.flag[i] = f;
        W.flag_bg[i] = img_at(f, &ui_wx_flag, 0, 0);
        W.flag_ico[i] = ui_icon(f, &ui_ico_cloud, 22, COL_V_NAVY);
        lv_obj_align(W.flag_ico[i], LV_ALIGN_TOP_MID, 0, 16);
        W.flag_name[i] = ui_voyage_caps(f, "MON", COL_V_RUST);
        lv_obj_set_style_text_letter_space(W.flag_name[i], 1, 0);
        lv_obj_align(W.flag_name[i], LV_ALIGN_TOP_MID, 0, 42);
        W.flag_hi[i] = ui_label(f, "--", &ui_font_fredoka_15, COL_V_DEEP);
        lv_obj_set_style_text_letter_space(W.flag_hi[i], 1, 0);
        lv_obj_set_style_text_line_space(W.flag_hi[i], 0, 0);
        lv_obj_align(W.flag_hi[i], LV_ALIGN_TOP_MID, 1, 59);
        W.flag_lo[i] = ui_label(f, "--", &ui_font_fredoka_11, 0x8A5A3A);
        lv_obj_set_style_text_line_space(W.flag_lo[i], 0, 0);
        lv_obj_align(W.flag_lo[i], LV_ALIGN_TOP_MID, 0, 80);
    }
    o = img_at(root, &ui_wx_rope, 22, 348);
    (void)o;

    {
        deck_obj_t d;

        if (deck_get_obj(s_id, &d) &&
                weather_should_queue_on_view(d.attr.weather.place[0] != '\0', d.attr.weather.live)) {
            weather_request_forecast();
        }
    }
    paint_weather();
    W.paint_seq = deck_seq();
    W.timer = lv_timer_create(wx_tick, WX_FPS_MS, NULL);
    wx_tick(NULL);
}

static void poll_weather(void)
{
    uint32_t seq = deck_seq();

    if (seq == W.paint_seq) {
        return;
    }
    W.paint_seq = seq;
    paint_weather();
}

static void exit_weather(void)
{
    if (W.timer != NULL) {
        lv_timer_delete(W.timer);
    }
    if (W.needle != NULL) {
        lv_anim_delete(W.needle, needle_rot_cb);
    }
    memset(&W, 0, sizeof(W));
    stage_root_exit();
}

/* ==== City (weather settings) ============================================================ */
static void show_city_keyboard(void)
{
    uint8_t i;

    if (s_kb == NULL || s_ta == NULL) {
        return;
    }
    lv_keyboard_set_textarea(s_kb, s_ta);
    lv_obj_set_hidden(s_kb, false);
    lv_obj_move_foreground(s_kb);
    /* figma .city-typing: the port pill, results, sea and sky decorations step aside */
    lv_obj_set_hidden(s_port, true);
    lv_obj_set_hidden(s_results, true);
    lv_obj_set_hidden(s_city_sea, true);
    for (i = 0; i < 3; i++) {
        lv_obj_set_hidden(s_city_deco[i], true);
    }
}

static void hide_city_keyboard(void)
{
    uint8_t i;

    if (s_kb == NULL) {
        return;
    }
    lv_keyboard_set_textarea(s_kb, NULL);
    lv_obj_set_hidden(s_kb, true);
    lv_obj_set_hidden(s_port, false);
    lv_obj_set_hidden(s_results, false);
    lv_obj_set_hidden(s_city_sea, false);
    for (i = 0; i < 3; i++) {
        lv_obj_set_hidden(s_city_deco[i], false);
    }
}

static void on_city_focus(lv_event_t *e)
{
    (void)e;
    show_city_keyboard();
}

static void on_city_kb_cancel(lv_event_t *e)
{
    (void)e;
    hide_city_keyboard();
}

static void paint_go(void)
{
    const char *q = s_ta != NULL ? lv_textarea_get_text(s_ta) : "";
    bool any = false;

    if (s_go == NULL) {
        return;
    }
    for (; q != NULL && *q != '\0'; q++) {
        if (*q != ' ') {
            any = true;
            break;
        }
    }
    /* figma .city-go / :disabled */
    lv_obj_set_style_bg_color(s_go, ui_col(any ? COL_V_CORAL : 0xE9B4A6), 0);
    lv_obj_set_style_border_color(s_go, ui_col(any ? WX_INK : 0x6D7D88), 0);
    lv_obj_set_style_shadow_color(s_go, ui_col(any ? WX_INK : 0x6D7D88), 0);
    if (any) {
        lv_obj_set_clickable(s_go, true);
    } else {
        lv_obj_set_clickable(s_go, false);
    }
}

static void on_city_text(lv_event_t *e)
{
    (void)e;
    paint_go();
}

static void on_pick_hit(lv_event_t *e)
{
    weather_geocode_hit_t *hit = lv_event_get_user_data(e);

    if (hit == NULL) {
        return;
    }
    (void)deck_weather_set_place(s_id, hit->name, hit->lat, hit->lon);
#ifdef UI_SIM
    (void)weather_fetch_once(s_id);
#endif
    weather_request_forecast();
    ui_sm_post(EVENT_OPEN_WEATHER);
}

/* dashed ink border of the empty-results box (figma .city-empty: 3px dashed) */
static void dashed_box_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target_obj(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_line_dsc_t d;
    lv_draw_arc_dsc_t arc;
    lv_area_t a;
    const int32_t r = 12;
    const int32_t h = 1; /* half the line width, inset so the 3px line sits inside */

    lv_obj_get_coords(obj, &a);
    lv_draw_line_dsc_init(&d);
    d.color = ui_col(WX_INK);
    d.width = 3;
    d.dash_width = 9;
    d.dash_gap = 6;
    d.p1.x = a.x1 + r; d.p1.y = a.y1 + h; d.p2.x = a.x2 - r; d.p2.y = a.y1 + h;
    lv_draw_line(layer, &d);
    d.p1.y = a.y2 - h; d.p2.y = a.y2 - h;
    lv_draw_line(layer, &d);
    d.p1.x = a.x1 + h; d.p1.y = a.y1 + r; d.p2.x = a.x1 + h; d.p2.y = a.y2 - r;
    lv_draw_line(layer, &d);
    d.p1.x = a.x2 - h; d.p2.x = a.x2 - h;
    lv_draw_line(layer, &d);
    lv_draw_arc_dsc_init(&arc);
    arc.color = ui_col(WX_INK);
    arc.width = 3;
    arc.radius = (uint16_t)(r + 1);
    arc.center.x = a.x1 + r; arc.center.y = a.y1 + r; arc.start_angle = 180; arc.end_angle = 270;
    lv_draw_arc(layer, &arc);
    arc.center.x = a.x2 - r; arc.start_angle = 270; arc.end_angle = 360;
    lv_draw_arc(layer, &arc);
    arc.center.y = a.y2 - r; arc.start_angle = 0; arc.end_angle = 90;
    lv_draw_arc(layer, &arc);
    arc.center.x = a.x1 + r; arc.start_angle = 90; arc.end_angle = 180;
    lv_draw_arc(layer, &arc);
}

static void compass_rot_cb(void *var, int32_t v)
{
    lv_image_set_rotation(var, v);
}

static void city_empty(const char *text)
{
    lv_obj_t *box = lv_obj_create(s_hits);
    lv_obj_t *lab;
    lv_anim_t a;

    ui_strip(box);
    lv_obj_set_clickable(box, false);
    lv_obj_set_size(box, 432, 72);
    lv_obj_set_style_radius(box, 12, 0);
    lv_obj_set_style_bg_color(box, ui_col(0xFFFAF0), 0);
    lv_obj_set_style_bg_opa(box, (lv_opa_t)235, 0);
    lv_obj_add_event_cb(box, dashed_box_cb, LV_EVENT_DRAW_POST, NULL);
    s_compass = img_at(box, &ui_wx_city_compass, 17, 13);
    lv_image_set_pivot(s_compass, 23, 23);
    lv_image_set_antialias(s_compass, true);
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_compass);
    lv_anim_set_values(&a, -180, 180);
    lv_anim_set_duration(&a, 6000);
    lv_anim_set_playback_duration(&a, 6000);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_exec_cb(&a, compass_rot_cb);
    lv_anim_start(&a);
    lab = ui_label(box, text, &ui_font_dm_bold_12, WX_INK);
    lv_obj_set_style_text_line_space(lab, 2, 0);
    lv_label_set_long_mode(lab, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(lab, 320);
    lv_obj_align(lab, LV_ALIGN_LEFT_MID, 75, 0);
}

static void rebuild_hits(const weather_geocode_hit_t *hits, uint8_t n, bool busy)
{
    static weather_geocode_hit_t stored[WEATHER_GEOCODE_MAX];
    deck_obj_t o;
    const char *q = s_ta != NULL ? lv_textarea_get_text(s_ta) : "";
    uint8_t i;

    if (s_hits == NULL) {
        return;
    }
    if (s_compass != NULL) {
        lv_anim_delete(s_compass, compass_rot_cb);
        s_compass = NULL;
    }
    lv_obj_clean(s_hits);
    if (busy) {
        city_empty("Searching the charts...");
        return;
    }
    if (n == 0) {
        city_empty(q != NULL && q[0] != '\0' ? "No land by that name on the chart. Try another spelling."
                                             : "Name an island or city, then tap Spy.");
        return;
    }
    (void)deck_get_obj(s_id, &o);
    for (i = 0; i < n && i < WEATHER_GEOCODE_MAX; i++) {
        lv_obj_t *row = lv_button_create(s_hits);
        lv_obj_t *txt;
        lv_obj_t *lab;
        char meta[40];
        bool cur = strcmp(hits[i].name, o.attr.weather.place) == 0;

        stored[i] = hits[i];
        ui_strip(row);
        ui_clickable(row);
        lv_obj_set_size(row, 432, 52);
        lv_obj_set_style_radius(row, 12, 0);
        if (cur) {
            vgrad(row, 0xFFF1C4, 0xFFD84A);
        } else {
            vgrad(row, 0xFFFFFF, 0xE5F2FB);
        }
        ink_edge(row, 3, 3);
        lv_obj_set_style_translate_x(row, 2, LV_STATE_PRESSED);
        lv_obj_set_style_translate_y(row, 2, LV_STATE_PRESSED);
        lv_obj_set_style_shadow_offset_x(row, 1, LV_STATE_PRESSED);
        lv_obj_set_style_shadow_offset_y(row, 1, LV_STATE_PRESSED);
        lv_obj_set_style_pad_left(row, 7, 0);
        lv_obj_set_style_pad_right(row, 9, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(row, 10, 0);
        (void)img_at(row, &ui_wx_city_pin, 0, 0);
        txt = lv_obj_create(row);
        ui_strip(txt);
        lv_obj_set_clickable(txt, false);
        lv_obj_set_flex_grow(txt, 1);
        lv_obj_set_height(txt, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
        lab = ui_label(txt, stored[i].name, &ui_font_fredoka_16, WX_INK);
        lv_obj_set_style_text_line_space(lab, 0, 0);
        /* a chart position instead of a country: the geocoder gives us coordinates */
        snprintf(meta, sizeof(meta), "%.2f %c, %.2f %c", (double)fabsf(stored[i].lat),
                 stored[i].lat >= 0.0f ? 'N' : 'S', (double)fabsf(stored[i].lon), stored[i].lon >= 0.0f ? 'E' : 'W');
        lab = ui_label(txt, meta, &ui_font_dm_bold_11, 0x4B6573);
        lv_obj_set_style_text_line_space(lab, 0, 0);
        (void)ui_icon(row, &ui_ico_chevron, 18, WX_INK);
        lv_obj_add_event_cb(row, on_pick_hit, LV_EVENT_SHORT_CLICKED, &stored[i]);
    }
}

static void paint_hits(void)
{
    weather_geocode_hit_t hits[WEATHER_GEOCODE_MAX];
    uint8_t n;

    s_geo_seen = weather_geocode_seq();
    n = weather_geocode_copy(hits, WEATHER_GEOCODE_MAX);
    rebuild_hits(hits, n, weather_geocode_busy());
}

static void poll_settings(void)
{
    if (s_hits == NULL) {
        return;
    }
    if (weather_geocode_seq() != s_geo_seen) {
        paint_hits();
    }
}

static void on_search(lv_event_t *e)
{
    char q[DECK_WEATHER_PLACE_LEN];

    (void)e;
    /* copy first: hiding the keyboard defocuses the field, and LVGL may move its text */
    snprintf(q, sizeof(q), "%s", s_ta != NULL && lv_textarea_get_text(s_ta) != NULL ? lv_textarea_get_text(s_ta) : "");
    ESP_LOGI("weather_ui", "Search q='%s'", q);
    hide_city_keyboard();
    weather_geocode_request(q);
    paint_hits();
}

static void city_tick(lv_timer_t *t)
{
    uint32_t now = lv_tick_get();

    (void)t;
    if (s_city_deco[1] != NULL) {
        lv_obj_set_style_translate_x(s_city_deco[1], tri26(now, 16000, false), 0);
        lv_obj_set_style_translate_x(s_city_deco[2], tri26(now, 22000, true), 0);
    }
}

static void enter_settings(lv_obj_t *root)
{
    deck_obj_t o;
    lv_obj_t *sky;
    lv_obj_t *bar;
    lv_obj_t *lab;
    lv_obj_t *field;
    lv_obj_t *txt;

    s_id = deck_create(DECK_TYPE_WEATHER, "Weather");
    (void)deck_get_obj(s_id, &o);
    stage_root(root, 0x6FC3EC);

    /* day sky: #6fc3ec -> #9fd8f2 (58 %) -> #cfeefa (80 %) */
    sky = box_at(root, 0, 0, 480, 279);
    vgrad(sky, 0x6FC3EC, 0x9FD8F2);
    sky = box_at(root, 0, 279, 480, 105);
    vgrad(sky, 0x9FD8F2, 0xCFEEFA);
    sky = box_at(root, 0, 384, 480, 96);
    lv_obj_set_style_bg_color(sky, ui_col(0xCFEEFA), 0);
    lv_obj_set_style_bg_opa(sky, LV_OPA_COVER, 0);
    s_city_deco[0] = img_at(root, &ui_wx_sun, 400 + 23 - 55, 66 + 23 - 55);
    lv_image_set_scale(s_city_deco[0], 203); /* 46 px disc */
    s_city_deco[1] = img_at(root, &ui_wx_cloud_a_day, 342 - (ui_wx_cloud_org[0][0] * 169) / 256,
                            132 - (ui_wx_cloud_org[0][1] * 169) / 256);
    lv_image_set_pivot(s_city_deco[1], 0, 0);
    lv_image_set_scale(s_city_deco[1], 169);
    s_city_deco[2] = img_at(root, &ui_wx_cloud_c_day, 56 - (ui_wx_cloud_org[2][0] * 293) / 256,
                            358 - (ui_wx_cloud_org[2][1] * 293) / 256);
    lv_image_set_pivot(s_city_deco[2], 0, 0);
    lv_image_set_scale(s_city_deco[2], 293);
    s_city_sea = img_at(root, &ui_wx_city_sea, 0, 402);

    bar = ui_title_bar_lookout(root, "LOOKOUT", "Next island", on_back_weather, NULL, true);
    lv_obj_set_size(bar, 436, 56);
    lv_obj_set_pos(bar, 22, 16);

    /* "Anchored at" pill (figma .city-port) */
    s_port = box_at(root, 22, 83, LV_SIZE_CONTENT, 46);
    lv_obj_set_style_pad_left(s_port, 7, 0);
    lv_obj_set_style_pad_right(s_port, 14, 0);
    lv_obj_set_style_radius(s_port, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_port, ui_col(0xFFD84A), 0);
    lv_obj_set_style_bg_opa(s_port, LV_OPA_COVER, 0);
    ink_edge(s_port, 3, 3);
    lv_obj_set_flex_flow(s_port, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_port, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(s_port, 10, 0);
    (void)img_at(s_port, &ui_wx_city_anchor, 0, 0);
    txt = lv_obj_create(s_port);
    ui_strip(txt);
    lv_obj_set_clickable(txt, false);
    lv_obj_set_size(txt, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lab = ui_label(txt, "ANCHORED AT", &ui_font_home_meta, 0x8A3A28);
    lv_obj_set_style_text_letter_space(lab, 2, 0);
    lv_obj_set_style_text_line_space(lab, 0, 0);
    lab = ui_label(txt, o.attr.weather.place[0] != '\0' ? o.attr.weather.place : "No island yet",
                   &ui_font_fredoka_16, WX_INK);
    lv_obj_set_style_text_line_space(lab, 0, 0);
    lv_obj_set_style_max_width(lab, 340, 0);
    lv_label_set_long_mode(lab, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_update_layout(s_port);
    lv_obj_set_style_transform_pivot_x(s_port, lv_obj_get_width(s_port) / 2, 0);
    lv_obj_set_style_transform_pivot_y(s_port, 23, 0);
    lv_obj_set_style_transform_rotation(s_port, -15, 0);

    /* search row: spyglass field + Spy button */
    lab = ui_voyage_caps(root, "CHART A COURSE TO", WX_INK);
    lv_obj_set_pos(lab, 24, 151);
    field = box_at(root, 22, 169, 362, 46);
    lv_obj_set_style_radius(field, 12, 0);
    lv_obj_set_style_bg_color(field, ui_col(0xFFFAF0), 0);
    lv_obj_set_style_bg_opa(field, LV_OPA_COVER, 0);
    ink_edge(field, 3, 3);
    (void)img_at(field, &ui_wx_city_spyglass, 10, 9);
    s_ta = lv_textarea_create(field);
    lv_textarea_set_one_line(s_ta, true);
    lv_textarea_set_placeholder_text(s_ta, "Island or city name");
    lv_obj_set_pos(s_ta, 38, 0);
    lv_obj_set_size(s_ta, 306, 40);
    lv_obj_set_style_bg_opa(s_ta, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_ta, 0, 0);
    lv_obj_set_style_shadow_width(s_ta, 0, 0);
    lv_obj_set_style_outline_width(s_ta, 0, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_width(s_ta, 0, LV_STATE_FOCUS_KEY);
    lv_obj_set_style_pad_all(s_ta, 0, 0);
    lv_obj_set_style_pad_top(s_ta, 11, 0);
    lv_obj_set_style_text_font(s_ta, &ui_font_fredoka_15, 0);
    lv_obj_set_style_text_color(s_ta, ui_col(WX_INK), 0);
    lv_obj_set_style_text_color(s_ta, ui_col(0x8B9AA3), LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_set_style_border_width(s_ta, 0, LV_PART_CURSOR);
    lv_obj_set_style_border_width(s_ta, 2, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_side(s_ta, LV_BORDER_SIDE_LEFT, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(s_ta, ui_col(WX_INK), LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(s_ta, LV_OPA_TRANSP, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_add_event_cb(s_ta, on_city_focus, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(s_ta, on_city_focus, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(s_ta, on_city_text, LV_EVENT_VALUE_CHANGED, NULL);

    s_go = lv_button_create(root);
    ui_strip(s_go);
    ui_clickable(s_go);
    lv_obj_set_pos(s_go, 392, 169);
    lv_obj_set_size(s_go, 66, 46);
    lv_obj_set_style_radius(s_go, 12, 0);
    lv_obj_set_style_bg_opa(s_go, LV_OPA_COVER, 0);
    ink_edge(s_go, 3, 3);
    lv_obj_set_style_translate_x(s_go, 2, LV_STATE_PRESSED);
    lv_obj_set_style_translate_y(s_go, 2, LV_STATE_PRESSED);
    lv_obj_set_style_shadow_offset_x(s_go, 1, LV_STATE_PRESSED);
    lv_obj_set_style_shadow_offset_y(s_go, 1, LV_STATE_PRESSED);
    lab = ui_label(s_go, "Spy", &ui_font_fredoka_15, 0xFFF6E0);
    lv_obj_center(lab);
    lv_obj_add_event_cb(s_go, on_search, LV_EVENT_SHORT_CLICKED, NULL);
    paint_go();

    /* results: "Islands sighted" */
    s_results = box_at(root, 22, 227, 436, 240);
    lab = ui_voyage_caps(s_results, "ISLANDS SIGHTED", WX_INK);
    lv_obj_set_pos(lab, 2, 0);
    s_hits = box_at(s_results, 0, 27, 436, 213);
    lv_obj_set_flex_flow(s_hits, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(s_hits, 8, 0);
    lv_obj_set_style_pad_bottom(s_hits, 6, 0);
    lv_obj_set_scrollable(s_hits, true);
    lv_obj_set_scroll_dir(s_hits, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(s_hits, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_overflow_visible(s_hits, false);
    s_geo_seen = weather_geocode_seq();
    rebuild_hits(NULL, 0, false);

    lv_obj_set_clickable(lv_layer_top(), false);
    s_kb = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(s_kb, 480, 200);
    lv_obj_align(s_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    ui_style_keyboard_voyage(s_kb);
    lv_obj_set_clickable(s_kb, true);
    lv_obj_add_event_cb(s_kb, on_search, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(s_kb, on_city_kb_cancel, LV_EVENT_CANCEL, NULL);
    hide_city_keyboard();
    s_city_timer = lv_timer_create(city_tick, 200, NULL);
}

static void exit_settings(void)
{
    if (s_city_timer != NULL) {
        lv_timer_delete(s_city_timer);
        s_city_timer = NULL;
    }
    if (s_compass != NULL) {
        lv_anim_delete(s_compass, compass_rot_cb);
        s_compass = NULL;
    }
    if (s_kb != NULL) {
        lv_obj_delete(s_kb);
        s_kb = NULL;
    }
    s_ta = NULL;
    s_go = NULL;
    s_port = NULL;
    s_results = NULL;
    s_hits = NULL;
    s_city_sea = NULL;
    memset(s_city_deco, 0, sizeof(s_city_deco));
    stage_root_exit();
}

void scr_weather_reg(void)
{
    static const ui_scr_ops_t ops = {
        .state = STATE_WEATHER,
        .on_entry = enter_weather,
        .on_do = poll_weather,
        .on_exit = exit_weather,
    };
    static const ui_scr_ops_t setup = {
        .state = STATE_WEATHER_SETTINGS,
        .on_entry = enter_settings,
        .on_do = poll_settings,
        .on_exit = exit_settings,
    };
    static const ui_scr_ops_t idle = {
        .state = STATE_IDLE_WEATHER,
        .on_entry = enter_weather,
        .on_do = poll_weather,
        .on_exit = exit_weather,
    };

    ui_scr_reg(&ops);
    ui_scr_reg(&setup);
    ui_scr_reg(&idle);
}
