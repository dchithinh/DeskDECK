#include "scr_weather.h"

#include "deck/deck.h"
#include "ui_priv.h"
#include "ui_scr.h"
#include "ui_sm.h"
#include "ui_theme.h"
#include "weather/weather.h"

#include "esp_log.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef UI_SIM
#include "esp_heap_caps.h"
#endif

#if LV_COLOR_FORMAT_DEFAULT == LV_COLOR_FORMAT_RGB565
#define WX_GLOW_DITHER 1
#endif

static deck_id_t s_id;
static lv_obj_t *s_city;
static lv_obj_t *s_meta;
static lv_obj_t *s_temp;
static lv_obj_t *s_hum;
static lv_obj_t *s_wind;
static lv_obj_t *s_feels;
static lv_obj_t *s_wx_root;
static lv_obj_t *s_wash;
static lv_obj_t *s_orb;
static lv_obj_t *s_sun;
static uint32_t s_paint_seq;
#define ORB_MAX 78
#define GLOW_SIZE 480
#define BOLT_W 22
#define BOLT_H 38
static LV_ATTRIBUTE_MEM_ALIGN uint8_t s_orb_px[ORB_MAX * ORB_MAX * 4];
static lv_image_dsc_t s_orb_img;
#ifdef WX_GLOW_DITHER
static uint8_t *s_glow_px;
static lv_image_dsc_t s_glow_img;
#else
static lv_grad_dsc_t s_wash_grad;
#endif
static lv_obj_t *s_cloud_a;
static lv_obj_t *s_cloud_b;
static lv_obj_t *s_drop[3];
static lv_obj_t *s_bolt;
static LV_ATTRIBUTE_MEM_ALIGN uint8_t s_bolt_px[BOLT_W * BOLT_H * 4];
static lv_image_dsc_t s_bolt_img;
static lv_obj_t *s_day_card[DECK_WEATHER_DAYS];
static lv_obj_t *s_day_high[DECK_WEATHER_DAYS];
static lv_obj_t *s_day_low[DECK_WEATHER_DAYS];
static lv_obj_t *s_day_name[DECK_WEATHER_DAYS];
static lv_obj_t *s_day_ico[DECK_WEATHER_DAYS];
static lv_obj_t *s_ta;
static lv_obj_t *s_kb;
static lv_obj_t *s_hits;
static uint32_t s_geo_seen;

static void place_ambient(void);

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

static void weekday_name(uint32_t key, bool full, char *buf, size_t cap)
{
    static const char *full_n[] = {
        "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
    };
    static const char *short_n[] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
    int w = weekday_sun0(key);

    if (w < 0) {
        snprintf(buf, cap, "--");
        return;
    }
    snprintf(buf, cap, "%s", full ? full_n[w] : short_n[w]);
}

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

static void show_city_keyboard(void)
{
    if (s_kb == NULL || s_ta == NULL) {
        return;
    }
    lv_keyboard_set_textarea(s_kb, s_ta);
    lv_obj_set_size(s_kb, 480, 200);
    lv_obj_align(s_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    ui_style_keyboard(s_kb);
    lv_obj_set_hidden(s_kb, false);
    lv_obj_move_foreground(s_kb);
    if (s_hits != NULL) {
        lv_obj_set_hidden(s_hits, true);
    }
}

static void hide_city_keyboard(void)
{
    if (s_kb == NULL) {
        return;
    }
    lv_keyboard_set_textarea(s_kb, NULL);
    lv_obj_set_hidden(s_kb, true);
    if (s_hits != NULL) {
        lv_obj_set_hidden(s_hits, false);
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

static lv_obj_t *make_puff(lv_obj_t *parent, int32_t x, int32_t y, int32_t size, uint32_t col)
{
    lv_obj_t *p = lv_obj_create(parent);

    ui_strip(p);
    lv_obj_set_size(p, size, size);
    lv_obj_set_pos(p, x, y);
    lv_obj_set_style_radius(p, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(p, lv_color_hex(col), 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
    return p;
}

static lv_obj_t *make_cloud(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h,
                            uint32_t col)
{
    const int32_t bump = 28;
    const int32_t sh = 18;
    const int32_t shy = 8;
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_t *body;

    ui_strip(c);
    lv_obj_set_size(c, w + sh * 2, h + bump + sh + shy);
    lv_obj_set_pos(c, x - sh, y - bump);
    lv_obj_set_style_clip_corner(c, false, 0);
    body = lv_obj_create(c);
    ui_strip(body);
    lv_obj_set_size(body, w, h);
    lv_obj_set_pos(body, sh, bump);
    lv_obj_set_style_radius(body, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(body, lv_color_hex(col), 0);
    lv_obj_set_style_bg_opa(body, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(body, sh, 0);
    lv_obj_set_style_shadow_color(body, lv_color_hex(0x000000), 0);
    lv_obj_set_style_shadow_opa(body, 56, 0);
    lv_obj_set_style_shadow_offset_y(body, shy, 0);
    make_puff(c, sh + 18, bump - 28, 58, col);
    make_puff(c, sh + w - 22 - 42, bump - 18, 42, col);
    return c;
}

static uint8_t mix_ch(uint8_t a, uint8_t b, uint32_t t)
{
    return (uint8_t)((a * (256u - t) + b * t) >> 8);
}

static uint32_t isqrt_u32(uint32_t n)
{
    uint32_t x;
    uint32_t y;

    if (n <= 1u) {
        return n;
    }
    x = n;
    y = (x + 1u) >> 1;
    while (y < x) {
        x = y;
        y = (x + n / x) >> 1;
    }
    return x;
}

static void finish_orb_img(int32_t d)
{
    s_orb_img.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_orb_img.header.cf = LV_COLOR_FORMAT_ARGB8888;
    s_orb_img.header.flags = 0;
    s_orb_img.header.w = (uint32_t)d;
    s_orb_img.header.h = (uint32_t)d;
    s_orb_img.header.stride = (uint32_t)d * 4u;
    s_orb_img.header.reserved_2 = 0;
    s_orb_img.data_size = (uint32_t)d * (uint32_t)d * 4u;
    s_orb_img.data = s_orb_px;
}

static void raster_sun(int32_t d, uint32_t hi, uint32_t mid, uint32_t rim)
{
    int32_t r = d / 2;
    int32_t r2 = r * r;
    int32_t r_aa2 = (r > 1) ? (r - 1) * (r - 1) : 0;
    int32_t gx = (d * 35) / 100;
    int32_t gy = (d * 30) / 100;
    int32_t grad_r = (d * 80) / 100;
    int32_t x;
    int32_t y;
    uint8_t hr = (uint8_t)((hi >> 16) & 0xFFu);
    uint8_t hg = (uint8_t)((hi >> 8) & 0xFFu);
    uint8_t hb = (uint8_t)(hi & 0xFFu);
    uint8_t mr = (uint8_t)((mid >> 16) & 0xFFu);
    uint8_t mg = (uint8_t)((mid >> 8) & 0xFFu);
    uint8_t mb = (uint8_t)(mid & 0xFFu);
    uint8_t rr = (uint8_t)((rim >> 16) & 0xFFu);
    uint8_t rg = (uint8_t)((rim >> 8) & 0xFFu);
    uint8_t rb = (uint8_t)(rim & 0xFFu);

    if (d < 8 || d > ORB_MAX) {
        return;
    }
    if (grad_r < 1) {
        grad_r = 1;
    }
    for (y = 0; y < d; y++) {
        int32_t dy = y - r;

        for (x = 0; x < d; x++) {
            int32_t dx = x - r;
            int32_t d2 = dx * dx + dy * dy;
            uint8_t *p = &s_orb_px[((y * d) + x) * 4];
            uint8_t a;
            uint32_t t;
            uint32_t gd;
            uint8_t cr;
            uint8_t cg;
            uint8_t cb;

            if (d2 >= r2) {
                p[0] = 0;
                p[1] = 0;
                p[2] = 0;
                p[3] = 0;
                continue;
            }
            a = 255;
            if (r > 1 && d2 > r_aa2) {
                a = (uint8_t)(((r2 - d2) * 255) / (r2 - r_aa2));
            }
            gd = isqrt_u32((uint32_t)((x - gx) * (x - gx) + (y - gy) * (y - gy)));
            t = (gd * 256u) / (uint32_t)grad_r;
            if (t > 256u) {
                t = 256u;
            }
            if (t < 140u) {
                uint32_t u = (t * 256u) / 140u;

                cr = mix_ch(hr, mr, u);
                cg = mix_ch(hg, mg, u);
                cb = mix_ch(hb, mb, u);
            } else {
                uint32_t u = ((t - 140u) * 256u) / (256u - 140u);

                cr = mix_ch(mr, rr, u);
                cg = mix_ch(mg, rg, u);
                cb = mix_ch(mb, rb, u);
            }
            p[0] = cb;
            p[1] = cg;
            p[2] = cr;
            p[3] = a;
        }
    }
    finish_orb_img(d);
}

static float circle_cov(float dist, float radius, float aa)
{
    float t;

    if (aa < 0.001f) {
        return (dist <= radius) ? 1.0f : 0.0f;
    }
    t = ((radius - dist) / aa) + 0.5f;
    if (t <= 0.0f) {
        return 0.0f;
    }
    if (t >= 1.0f) {
        return 1.0f;
    }
    return t;
}

static void raster_moon(int32_t d, uint32_t hi, uint32_t mid, uint32_t rim, uint8_t dim)
{
    int32_t x;
    int32_t y;
    float half;
    float c40;
    float s40;
    int32_t gx;
    int32_t gy;
    int32_t grad_r;
    uint8_t hr = (uint8_t)((hi >> 16) & 0xFFu);
    uint8_t hg = (uint8_t)((hi >> 8) & 0xFFu);
    uint8_t hb = (uint8_t)(hi & 0xFFu);
    uint8_t mr = (uint8_t)((mid >> 16) & 0xFFu);
    uint8_t mg = (uint8_t)((mid >> 8) & 0xFFu);
    uint8_t mb = (uint8_t)(mid & 0xFFu);
    uint8_t rr = (uint8_t)((rim >> 16) & 0xFFu);
    uint8_t rg = (uint8_t)((rim >> 8) & 0xFFu);
    uint8_t rb = (uint8_t)(rim & 0xFFu);

    if (d < 8 || d > ORB_MAX) {
        return;
    }
    half = (float)d * 0.5f;
    c40 = cosf(0.6981317f);
    s40 = sinf(0.6981317f);
    gx = (d * 62) / 100;
    gy = (d * 32) / 100;
    grad_r = (d * 80) / 100;
    if (grad_r < 1) {
        grad_r = 1;
    }
    for (y = 0; y < d; y++) {
        for (x = 0; x < d; x++) {
            uint8_t *p = &s_orb_px[((y * d) + x) * 4];
            float dx = ((float)x + 0.5f) - half;
            float dy = ((float)y + 0.5f) - half;
            float rx = (dx * c40) - (dy * s40);
            float ry = (dx * s40) + (dy * c40);
            float scale = 24.0f / (float)d;
            float sx = ((-rx) + half) * scale;
            float sy = (ry + half) * scale;
            float odx = sx - 13.0f;
            float ody = sy - 12.0f;
            float cdx = sx - 6.4f;
            float cdy = sy - 11.2f;
            float aa = scale;
            float cov = circle_cov(sqrtf((odx * odx) + (ody * ody)), 9.0f, aa) *
                        (1.0f - circle_cov(sqrtf((cdx * cdx) + (cdy * cdy)), 8.7f, aa));
            uint8_t a;
            uint32_t t;
            uint32_t gd;
            uint8_t cr;
            uint8_t cg;
            uint8_t cb;

            if (cov <= 0.0f) {
                p[0] = 0;
                p[1] = 0;
                p[2] = 0;
                p[3] = 0;
                continue;
            }
            a = (uint8_t)((cov * 255.0f) + 0.5f);
            gd = isqrt_u32((uint32_t)((x - gx) * (x - gx) + (y - gy) * (y - gy)));
            t = (gd * 256u) / (uint32_t)grad_r;
            if (t > 256u) {
                t = 256u;
            }
            if (t < 140u) {
                uint32_t u = (t * 256u) / 140u;

                cr = mix_ch(hr, mr, u);
                cg = mix_ch(hg, mg, u);
                cb = mix_ch(hb, mb, u);
            } else {
                uint32_t u = ((t - 140u) * 256u) / (256u - 140u);

                cr = mix_ch(mr, rr, u);
                cg = mix_ch(mg, rg, u);
                cb = mix_ch(mb, rb, u);
            }
            p[0] = cb;
            p[1] = cg;
            p[2] = cr;
            p[3] = (uint8_t)(((uint16_t)a * (uint16_t)dim) / 255u);
        }
    }
    finish_orb_img(d);
}

static bool bolt_hit(int32_t x, int32_t y)
{
    static const int32_t vx[] = { 13, 4, 11, 8, 20, 13, 17 };
    static const int32_t vy[] = { 1, 21, 21, 36, 16, 16, 1 };
    const int n = 7;
    int i;
    int j;
    bool inside = false;

    for (i = 0, j = n - 1; i < n; j = i++) {
        if (((vy[i] > y) != (vy[j] > y)) &&
                (x < ((vx[j] - vx[i]) * (y - vy[i])) / (vy[j] - vy[i]) + vx[i])) {
            inside = !inside;
        }
    }
    return inside;
}

static void raster_bolt(void)
{
    int32_t x;
    int32_t y;

    for (y = 0; y < BOLT_H; y++) {
        for (x = 0; x < BOLT_W; x++) {
            uint8_t *p = &s_bolt_px[((y * BOLT_W) + x) * 4];

            if (bolt_hit(x, y)) {
                p[0] = 0x47;
                p[1] = 0xD5;
                p[2] = 0xF5;
                p[3] = 255;
            } else {
                p[0] = 0;
                p[1] = 0;
                p[2] = 0;
                p[3] = 0;
            }
        }
    }
    s_bolt_img.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_bolt_img.header.cf = LV_COLOR_FORMAT_ARGB8888;
    s_bolt_img.header.flags = 0;
    s_bolt_img.header.w = BOLT_W;
    s_bolt_img.header.h = BOLT_H;
    s_bolt_img.header.stride = (uint32_t)BOLT_W * 4u;
    s_bolt_img.header.reserved_2 = 0;
    s_bolt_img.data_size = (uint32_t)BOLT_W * (uint32_t)BOLT_H * 4u;
    s_bolt_img.data = s_bolt_px;
}

static void tint_cloud(lv_obj_t *cloud, uint32_t col)
{
    uint32_t i;

    if (cloud == NULL) {
        return;
    }
    for (i = 0; i < lv_obj_get_child_count(cloud); i++) {
        lv_obj_set_style_bg_color(lv_obj_get_child(cloud, i), lv_color_hex(col), 0);
    }
}

static lv_obj_t *make_drop(lv_obj_t *parent, int32_t x, int32_t y)
{
    lv_obj_t *d = lv_obj_create(parent);

    ui_strip(d);
    lv_obj_set_size(d, 8, 8);
    lv_obj_set_pos(d, x, y);
    lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(d, lv_color_hex(0x9EB4C4), 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
    lv_obj_set_hidden(d, true);
    return d;
}

static void place_ambient(void)
{
    int32_t pad_x;
    int32_t pad_y;

    if (s_wash == NULL || s_wx_root == NULL) {
        return;
    }
    pad_x = lv_obj_get_style_pad_left(s_wx_root, 0);
    pad_y = lv_obj_get_style_pad_top(s_wx_root, 0);
    lv_obj_set_size(s_wash, GLOW_SIZE, GLOW_SIZE);
    lv_obj_set_pos(s_wash, -pad_x, -pad_y);
}

static void wash_orb_center(int32_t *cx, int32_t *cy)
{
    lv_area_t oa;
    lv_area_t wa;

    *cx = GLOW_SIZE / 2;
    *cy = GLOW_SIZE / 2;
    if (s_wash == NULL || s_orb == NULL || s_wx_root == NULL) {
        return;
    }
    lv_obj_update_layout(s_wx_root);
    lv_obj_get_coords(s_orb, &oa);
    lv_obj_get_coords(s_wash, &wa);
    *cx = ((oa.x1 + oa.x2) / 2) - wa.x1;
    *cy = ((oa.y1 + oa.y2) / 2) - wa.y1;
}

#ifdef WX_GLOW_DITHER
static const uint8_t k_bayer8[8][8] = {
    {  0, 32,  8, 40,  2, 34, 10, 42 },
    { 48, 16, 56, 24, 50, 18, 58, 26 },
    { 12, 44,  4, 36, 14, 46,  6, 38 },
    { 60, 28, 52, 20, 62, 30, 54, 22 },
    {  3, 35, 11, 43,  1, 33,  9, 41 },
    { 51, 19, 59, 27, 49, 17, 57, 25 },
    { 15, 47,  7, 39, 13, 45,  5, 37 },
    { 63, 31, 55, 23, 61, 29, 53, 21 }
};

static uint8_t dither_q(uint8_t v, int step, uint8_t t)
{
    int d = (int)v + (step * (int)t) / 64 - step / 2;

    if (d < 0) {
        d = 0;
    }
    if (d > 255) {
        d = 255;
    }
    return (uint8_t)d;
}

static void *wx_glow_alloc(size_t n)
{
#ifdef UI_SIM
    return malloc(n);
#else
    return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#endif
}

static void paint_wash(uint32_t col, uint8_t peak)
{
    int32_t cx;
    int32_t cy;
    uint32_t r_max;
    uint8_t lr = (uint8_t)((col >> 16) & 0xFFu);
    uint8_t lg = (uint8_t)((col >> 8) & 0xFFu);
    uint8_t lb = (uint8_t)(col & 0xFFu);
    uint8_t br = (uint8_t)((COL_BG >> 16) & 0xFFu);
    uint8_t bg = (uint8_t)((COL_BG >> 8) & 0xFFu);
    uint8_t bb = (uint8_t)(COL_BG & 0xFFu);
    uint16_t *dst;
    int32_t y;

    if (s_wash == NULL) {
        return;
    }
    if (s_glow_px == NULL) {
        s_glow_px = wx_glow_alloc((size_t)GLOW_SIZE * (size_t)GLOW_SIZE * 2u);
        if (s_glow_px == NULL) {
            return;
        }
    }
    place_ambient();
    wash_orb_center(&cx, &cy);
    r_max = (uint32_t)(cx > 0 ? cx : GLOW_SIZE / 2);
    dst = (uint16_t *)s_glow_px;
    for (y = 0; y < GLOW_SIZE; y++) {
        int32_t dy = y - cy;
        uint32_t dy2 = (uint32_t)(dy * dy);
        int32_t x;

        for (x = 0; x < GLOW_SIZE; x++) {
            int32_t dx = x - cx;
            uint32_t dist = isqrt_u32((uint32_t)(dx * dx) + dy2);
            uint8_t t = k_bayer8[y & 7][x & 7];
            uint8_t r;
            uint8_t g;
            uint8_t b;
            uint32_t amt = 0;

            if (dist < r_max) {
                uint32_t d = (dist * 256u) / r_max;
                uint32_t inv = 256u - d;
                uint32_t t2 = (inv * inv) >> 8;

                amt = ((uint32_t)peak * t2) >> 8;
            }
            r = dither_q(mix_ch(br, lr, amt), 8, t);
            g = dither_q(mix_ch(bg, lg, amt), 4, t);
            b = dither_q(mix_ch(bb, lb, amt), 8, t);
            dst[(y * GLOW_SIZE) + x] = (uint16_t)(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3));
        }
    }
    s_glow_img.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_glow_img.header.cf = LV_COLOR_FORMAT_RGB565;
    s_glow_img.header.flags = 0;
    s_glow_img.header.w = GLOW_SIZE;
    s_glow_img.header.h = GLOW_SIZE;
    s_glow_img.header.stride = (uint32_t)GLOW_SIZE * 2u;
    s_glow_img.header.reserved_2 = 0;
    s_glow_img.data_size = (uint32_t)GLOW_SIZE * (uint32_t)GLOW_SIZE * 2u;
    s_glow_img.data = s_glow_px;
    lv_image_set_src(s_wash, &s_glow_img);
    lv_obj_set_style_image_recolor_opa(s_wash, LV_OPA_TRANSP, 0);
}
#else
static void paint_wash(uint32_t col, uint8_t peak)
{
    lv_color_t colors[LV_GRADIENT_MAX_STOPS];
    uint8_t fracs[LV_GRADIENT_MAX_STOPS];
    int n = LV_GRADIENT_MAX_STOPS;
    int i;
    int32_t cx;
    int32_t cy;
    uint8_t lr = (uint8_t)((col >> 16) & 0xFFu);
    uint8_t lg = (uint8_t)((col >> 8) & 0xFFu);
    uint8_t lb = (uint8_t)(col & 0xFFu);
    uint8_t br = (uint8_t)((COL_BG >> 16) & 0xFFu);
    uint8_t bg = (uint8_t)((COL_BG >> 8) & 0xFFu);
    uint8_t bb = (uint8_t)(COL_BG & 0xFFu);

    if (s_wash == NULL) {
        return;
    }
    if (n < 2) {
        n = 2;
    }
    for (i = 0; i < n; i++) {
        uint32_t d = (i * 256u) / (uint32_t)(n - 1);
        uint32_t inv = 256u - d;
        uint32_t t2 = (inv * inv) >> 8;
        uint32_t amt = ((uint32_t)peak * t2) >> 8;

        colors[i] = lv_color_make(mix_ch(br, lr, amt), mix_ch(bg, lg, amt), mix_ch(bb, lb, amt));
        fracs[i] = (uint8_t)((i * 255) / (n - 1));
    }
    lv_grad_init_stops(&s_wash_grad, colors, NULL, fracs, n);
    place_ambient();
    wash_orb_center(&cx, &cy);
    lv_grad_radial_init(&s_wash_grad, cx, cy, 0, cy, LV_GRAD_EXTEND_PAD);
    lv_obj_set_size(s_wash, GLOW_SIZE, GLOW_SIZE);
    lv_obj_set_style_bg_color(s_wash, ui_col(COL_BG), 0);
    lv_obj_set_style_bg_opa(s_wash, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_grad(s_wash, &s_wash_grad, 0);
}
#endif

static void paint_orb(weather_kind_t kind, bool is_day, bool empty)
{
    uint32_t col = weather_kind_orb_color_for(kind, is_day);
    bool clear = (kind == WEATHER_KIND_SUN);
    bool wet = (kind == WEATHER_KIND_RAIN || kind == WEATHER_KIND_STORM);
    int32_t orb = 78;
    int32_t orb_x = 180 - 40 - orb;
    int32_t orb_y = 2;
    uint8_t wash = 96;
    uint8_t i;

    if (s_orb == NULL || s_sun == NULL) {
        return;
    }
    if (empty) {
        lv_obj_set_hidden(s_orb, true);
        if (s_cloud_a != NULL) {
            lv_obj_set_hidden(s_cloud_a, true);
        }
        if (s_cloud_b != NULL) {
            lv_obj_set_hidden(s_cloud_b, true);
        }
        for (i = 0; i < 3; i++) {
            if (s_drop[i] != NULL) {
                lv_obj_set_hidden(s_drop[i], true);
            }
        }
        if (s_bolt != NULL) {
            lv_obj_set_hidden(s_bolt, true);
        }
        if (s_wash != NULL) {
            lv_obj_set_hidden(s_wash, true);
        }
        return;
    }
    if (s_wash != NULL) {
        lv_obj_set_hidden(s_wash, false);
    }
    if (clear) {
        wash = 128;
    } else if (wet || kind == WEATHER_KIND_SNOW) {
        wash = 84;
    }
    lv_obj_set_size(s_orb, orb, orb);
    lv_obj_set_pos(s_orb, orb_x, orb_y);
    lv_obj_set_hidden(s_orb, wet && is_day);
    if (!is_day) {
        uint8_t dim = 255;

        if (wet) {
            dim = 140;
        }
        raster_moon(orb, 0xFFF8E6, 0xF2E4B0, 0xC8B46A, dim);
    } else if (clear) {
        raster_sun(orb, 0xF7FFD6, COL_LIME, 0xC4E85A);
    } else if (kind == WEATHER_KIND_SNOW) {
        raster_sun(orb, 0xFFFFFF, 0xD7E3E8, 0x9BB0B8);
    } else if (!wet) {
        raster_sun(orb, 0xF4FFC4, COL_LIME, 0x9AAA4A);
    }
    lv_obj_set_size(s_sun, orb, orb);
    if (!wet || !is_day) {
        lv_image_set_src(s_sun, &s_orb_img);
    }
    lv_obj_set_style_bg_opa(s_orb, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(s_orb, 0, 0);
    if (s_wash != NULL) {
        paint_wash(col, wash);
    }
    if (s_cloud_a != NULL) {
        lv_obj_set_hidden(s_cloud_a, clear);
        tint_cloud(s_cloud_a, kind == WEATHER_KIND_STORM ? 0xD0CCD8 :
                   (kind == WEATHER_KIND_RAIN ? 0xE4E8EE : 0xDFE3D6));
    }
    if (s_cloud_b != NULL) {
        lv_obj_set_hidden(s_cloud_b, clear);
        tint_cloud(s_cloud_b, kind == WEATHER_KIND_STORM ? 0xB4AFC0 :
                   (kind == WEATHER_KIND_RAIN ? 0xCDD4DE : 0xC5CBB8));
    }
    for (i = 0; i < 3; i++) {
        if (s_drop[i] != NULL) {
            if (kind == WEATHER_KIND_STORM) {
                static const int32_t dx[] = { 74, 92, 110 };

                lv_obj_set_pos(s_drop[i], dx[i], i == 1 ? 134 : 132);
            } else {
                static const int32_t dx[] = { 72, 100, 128 };

                lv_obj_set_pos(s_drop[i], dx[i], i == 1 ? 134 : 132);
            }
            lv_obj_set_hidden(s_drop[i], !wet || clear);
        }
    }
    if (s_bolt != NULL) {
        lv_obj_set_hidden(s_bolt, kind != WEATHER_KIND_STORM);
    }
}

static void paint_weather(void)
{
    deck_obj_t o;
    char buf[64];
    weather_kind_t kind;
    uint8_t i;
    bool live;

    if (s_temp == NULL || !deck_get_obj(s_id, &o)) {
        return;
    }
    live = o.attr.weather.live;
    kind = live ? weather_kind_from_code(o.attr.weather.code) : WEATHER_KIND_CLOUD;
    if (s_city != NULL) {
        lv_label_set_text(s_city, o.attr.weather.place[0] != '\0' ? o.attr.weather.place : "No city set");
    }
    if (s_meta != NULL) {
        if (o.attr.weather.place[0] == '\0') {
            lv_label_set_text(s_meta, "Open Settings to set a city");
        } else if (!live) {
            lv_label_set_text(s_meta, "--");
        } else {
            weekday_name(o.attr.weather.days[0].date_key, true, buf, sizeof(buf));
            snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " - %s",
                     weather_kind_label(kind));
            lv_label_set_text(s_meta, buf);
        }
    }
    format_temp(buf, sizeof(buf), live, o.attr.weather.temp_c);
    lv_label_set_text(s_temp, buf);
    if (s_hum != NULL) {
        if (live) {
            snprintf(buf, sizeof(buf), "%u%%", (unsigned)o.attr.weather.humidity);
        } else {
            snprintf(buf, sizeof(buf), "--");
        }
        lv_label_set_text(s_hum, buf);
    }
    if (s_wind != NULL) {
        if (live) {
            snprintf(buf, sizeof(buf), "%u km/h", (unsigned)o.attr.weather.wind_kmh);
        } else {
            snprintf(buf, sizeof(buf), "--");
        }
        lv_label_set_text(s_wind, buf);
    }
    if (s_feels != NULL) {
        if (live) {
            snprintf(buf, sizeof(buf), "Feels %d°", (int)o.attr.weather.feels_c);
        } else {
            snprintf(buf, sizeof(buf), "Feels --");
        }
        lv_label_set_text(s_feels, buf);
    }
    paint_orb(kind, !live || o.attr.weather.is_day, o.attr.weather.place[0] == '\0');
    {
        static const char *const mon_sun[] = {
            "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"
        };
        int today_slot = monday_slot(weekday_sun0(deck_focus_date_key(time(NULL))));
        int8_t src[DECK_WEATHER_DAYS];

        for (i = 0; i < DECK_WEATHER_DAYS; i++) {
            src[i] = -1;
        }
        if (live) {
            for (i = 0; i < DECK_WEATHER_DAYS; i++) {
                int slot = monday_slot(weekday_sun0(o.attr.weather.days[i].date_key));

                if (slot >= 0 && slot < DECK_WEATHER_DAYS && src[slot] < 0) {
                    src[slot] = (int8_t)i;
                }
            }
        }
        for (i = 0; i < DECK_WEATHER_DAYS; i++) {
            int di = src[i];
            bool day_live = live && di >= 0;

            if (s_day_name[i] != NULL) {
                lv_label_set_text(s_day_name[i], mon_sun[i]);
            }
            if (s_day_ico[i] != NULL) {
                lv_image_set_src(s_day_ico[i],
                                 ui_weather_kind_icon(day_live ? weather_kind_from_code(
                                                                     o.attr.weather.days[di].code)
                                                               : WEATHER_KIND_CLOUD,
                                                      day_live));
            }
            if (s_day_high[i] != NULL) {
                format_temp(buf, sizeof(buf), day_live,
                            day_live ? o.attr.weather.days[di].high_c : 0);
                lv_label_set_text(s_day_high[i], buf);
            }
            if (s_day_low[i] != NULL) {
                if (day_live) {
                    snprintf(buf, sizeof(buf), "%d°", (int)o.attr.weather.days[di].low_c);
                } else {
                    snprintf(buf, sizeof(buf), "--");
                }
                lv_label_set_text(s_day_low[i], buf);
            }
            if (s_day_card[i] != NULL) {
                lv_obj_set_style_border_color(s_day_card[i],
                                              ui_col((int)i == today_slot ? COL_LIME : COL_LINE),
                                              0);
            }
        }
    }
}

static lv_obj_t *stat_row(lv_obj_t *parent, const lv_image_dsc_t *ico, lv_obj_t **value)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_t *lab;

    ui_strip(row);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 8, 0);
    ui_icon(row, ico, 18, COL_MUTED);
    lab = ui_label(row, "--", &ui_font_dm_18, COL_INK);
    *value = lab;
    return row;
}

static void enter_weather(lv_obj_t *root)
{
    lv_obj_t *hero;
    lv_obj_t *top;
    lv_obj_t *left;
    lv_obj_t *mid;
    lv_obj_t *art;
    lv_obj_t *days;
    uint8_t i;

    memset(s_day_card, 0, sizeof(s_day_card));
    memset(s_day_high, 0, sizeof(s_day_high));
    s_id = deck_create(DECK_TYPE_WEATHER, "Weather");
    s_wx_root = root;
    lv_obj_set_overflow_visible(root, true);
    lv_obj_set_style_clip_corner(root, false, 0);
#ifdef WX_GLOW_DITHER
    s_wash = lv_image_create(root);
    lv_obj_set_clickable(s_wash, false);
#else
    s_wash = lv_obj_create(root);
    ui_strip(s_wash);
    lv_obj_set_style_bg_opa(s_wash, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_wash, ui_col(COL_BG), 0);
#endif
    lv_obj_set_ignore_layout(s_wash, true);
    lv_obj_set_floating(s_wash, true);
    lv_obj_set_size(s_wash, GLOW_SIZE, GLOW_SIZE);
    lv_obj_move_background(s_wash);
    if (ui_sm_state() == STATE_IDLE_WEATHER) {
        ui_chrome_set_idle(true);
    } else {
        ui_chrome_set_idle(false);
        ui_title_bar_action(root, "", "", on_back_home, &ui_ico_settings, on_open_settings);
    }

    hero = lv_obj_create(root);
    ui_strip(hero);
    lv_obj_set_width(hero, lv_pct(100));
    lv_obj_set_flex_grow(hero, 1);
    lv_obj_set_flex_flow(hero, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(hero, 4, 0);

    top = lv_obj_create(hero);
    ui_strip(top);
    lv_obj_set_width(top, lv_pct(100));
    lv_obj_set_height(top, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(top, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_top(top, 12, 0);

    left = lv_obj_create(top);
    ui_strip(left);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(left, 6, 0);
    s_city = ui_label(left, "No city set", &ui_font_sg_27, COL_INK);
    lv_obj_set_style_max_width(s_city, 230, 0);
    s_meta = ui_label(left, "--", &ui_font_dm_16, COL_MUTED);

    s_temp = ui_label(top, "--", &ui_font_sg_42, COL_INK);
    lv_obj_set_style_text_letter_space(s_temp, 2, 0);

    lv_obj_set_overflow_visible(hero, true);
    mid = lv_obj_create(hero);
    ui_strip(mid);
    lv_obj_set_width(mid, lv_pct(100));
    lv_obj_set_flex_grow(mid, 1);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_overflow_visible(mid, true);

    left = lv_obj_create(mid);
    ui_strip(left);
    lv_obj_set_size(left, 150, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(left, 14, 0);
    stat_row(left, &ui_ico_droplet, &s_hum);
    stat_row(left, &ui_ico_wind, &s_wind);
    stat_row(left, &ui_ico_thermometer, &s_feels);

    art = lv_obj_create(mid);
    ui_strip(art);
    lv_obj_set_size(art, 180, 150);
    lv_obj_set_overflow_visible(art, true);
    lv_obj_set_style_clip_corner(art, false, 0);
    s_orb = lv_obj_create(art);
    ui_strip(s_orb);
    lv_obj_set_size(s_orb, 78, 78);
    lv_obj_set_pos(s_orb, 62, 2);
    lv_obj_set_style_radius(s_orb, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_overflow_visible(s_orb, true);
    s_sun = lv_image_create(s_orb);
    lv_obj_set_clickable(s_sun, false);
    lv_obj_set_size(s_sun, 78, 78);
    lv_image_set_inner_align(s_sun, LV_IMAGE_ALIGN_STRETCH);
    s_cloud_a = make_cloud(art, 30, 72, 118, 48, 0xDFE3D6);
    s_cloud_b = make_cloud(art, 74, 96, 86, 36, 0xC5CBB8);
    lv_obj_move_foreground(s_cloud_b);
    s_drop[0] = make_drop(art, 72, 132);
    s_drop[1] = make_drop(art, 100, 134);
    s_drop[2] = make_drop(art, 128, 132);
    raster_bolt();
    s_bolt = lv_image_create(art);
    lv_obj_set_clickable(s_bolt, false);
    lv_obj_set_size(s_bolt, BOLT_W, BOLT_H);
    lv_obj_set_pos(s_bolt, 130, 76);
    lv_image_set_src(s_bolt, &s_bolt_img);
    lv_image_set_inner_align(s_bolt, LV_IMAGE_ALIGN_STRETCH);
    lv_obj_set_hidden(s_bolt, true);

    days = lv_obj_create(root);
    ui_strip(days);
    lv_obj_set_width(days, lv_pct(100));
    lv_obj_set_height(days, 118);
    lv_obj_set_flex_flow(days, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(days, 5, 0);
    for (i = 0; i < DECK_WEATHER_DAYS; i++) {
        lv_obj_t *card = lv_obj_create(days);

        ui_strip(card);
        ui_style_card(card);
        lv_obj_set_flex_grow(card, 1);
        lv_obj_set_height(card, lv_pct(100));
        lv_obj_set_style_radius(card, 16, 0);
        lv_obj_set_style_pad_ver(card, 10, 0);
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                              LV_FLEX_ALIGN_CENTER);
        s_day_card[i] = card;
        s_day_ico[i] = ui_icon(card, &ui_ico_cloud, 22, COL_INK);
        s_day_name[i] = ui_label(card, "MON", &ui_font_dm_11, COL_MUTED);
        s_day_high[i] = ui_label(card, "--", &ui_font_sg_12, COL_INK);
        lv_obj_set_style_text_letter_space(s_day_high[i], 1, 0);
        s_day_low[i] = ui_label(card, "--", &ui_font_dm_11, COL_MUTED);
    }

    {
        deck_obj_t o;

        if (deck_get_obj(s_id, &o) &&
                weather_should_queue_on_view(o.attr.weather.place[0] != '\0',
                                            o.attr.weather.live)) {
            weather_request_forecast();
        }
    }
    paint_weather();
    s_paint_seq = deck_seq();
}

static void poll_weather(void)
{
    uint32_t seq = deck_seq();

    if (seq == s_paint_seq) {
        return;
    }
    s_paint_seq = seq;
    paint_weather();
}

static void exit_weather(void)
{
    ui_chrome_set_idle(false);
    s_city = NULL;
    s_meta = NULL;
    s_temp = NULL;
    s_hum = NULL;
    s_wind = NULL;
    s_feels = NULL;
    s_wx_root = NULL;
    s_wash = NULL;
#ifdef WX_GLOW_DITHER
    if (s_glow_px != NULL) {
        free(s_glow_px);
        s_glow_px = NULL;
    }
#endif
    s_orb = NULL;
    s_sun = NULL;
    s_cloud_a = NULL;
    s_cloud_b = NULL;
    s_drop[0] = NULL;
    s_drop[1] = NULL;
    s_drop[2] = NULL;
    s_bolt = NULL;
    memset(s_day_card, 0, sizeof(s_day_card));
    memset(s_day_high, 0, sizeof(s_day_high));
    memset(s_day_low, 0, sizeof(s_day_low));
    memset(s_day_name, 0, sizeof(s_day_name));
    memset(s_day_ico, 0, sizeof(s_day_ico));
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

static void rebuild_hits(const weather_geocode_hit_t *hits, uint8_t n, bool busy)
{
    uint8_t i;

    if (s_hits == NULL) {
        return;
    }
    lv_obj_clean(s_hits);
    if (busy) {
        ui_label(s_hits, "Searching...", &ui_font_dm_16, COL_INK);
        return;
    }
    if (n == 0) {
        ui_label(s_hits, "No matches yet - search a city name.", &ui_font_dm_11, COL_MUTED);
        return;
    }
    for (i = 0; i < n; i++) {
        lv_obj_t *row = lv_button_create(s_hits);
        lv_obj_t *txt;
        static weather_geocode_hit_t stored[WEATHER_GEOCODE_MAX];

        stored[i] = hits[i];
        ui_strip(row);
        ui_clickable(row);
        ui_style_card(row);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_height(row, 56);
        lv_obj_set_style_radius(row, 16, 0);
        lv_obj_set_style_pad_hor(row, 12, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        ui_icon(row, &ui_ico_sun, 22, COL_LIME);
        txt = lv_obj_create(row);
        ui_strip(txt);
        lv_obj_set_flex_grow(txt, 1);
        lv_obj_set_height(txt, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
        ui_label(txt, stored[i].name, &ui_font_sg_16, COL_INK);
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
    const char *q = "";

    (void)e;
    if (s_ta != NULL) {
        q = lv_textarea_get_text(s_ta);
    }
    ESP_LOGI("weather_ui", "Search q='%s'", q != NULL ? q : "");
    weather_geocode_request(q);
    paint_hits();
    hide_city_keyboard();
}

static void enter_settings(lv_obj_t *root)
{
    lv_obj_t *body;
    lv_obj_t *search;
    lv_obj_t *lab;

    s_id = deck_create(DECK_TYPE_WEATHER, "Weather");
    ui_title_bar_back(root, "WEATHER", "City", on_back_weather);

    body = lv_obj_create(root);
    ui_strip(body);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_flex_grow(body, 1);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(body, 8, 0);

    lab = ui_label(body, "SEARCH CITY", &ui_font_dm_11, COL_MUTED);
    lv_obj_set_style_text_letter_space(lab, 1, 0);

    s_ta = lv_textarea_create(body);
    ui_style_textarea(s_ta);
    lv_textarea_set_one_line(s_ta, true);
    lv_textarea_set_placeholder_text(s_ta, "Ho Chi Minh City");
    lv_obj_set_width(s_ta, lv_pct(100));
    lv_obj_add_event_cb(s_ta, on_city_focus, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(s_ta, on_city_focus, LV_EVENT_CLICKED, NULL);

    search = lv_button_create(body);
    ui_strip(search);
    ui_clickable(search);
    ui_style_primary_button(search);
    lv_obj_set_width(search, lv_pct(100));
    lv_obj_set_height(search, 43);
    lab = ui_label(search, "Search", &ui_font_dm_16, COL_LIME_INK);
    lv_obj_center(lab);
    lv_obj_add_event_cb(search, on_search, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(search, on_search, LV_EVENT_SHORT_CLICKED, NULL);

    lab = ui_label(body, "MATCHES", &ui_font_dm_11, COL_MUTED);
    lv_obj_set_style_text_letter_space(lab, 1, 0);
    s_hits = lv_obj_create(body);
    ui_strip(s_hits);
    ui_style_card(s_hits);
    lv_obj_set_width(s_hits, lv_pct(100));
    lv_obj_set_flex_grow(s_hits, 1);
    lv_obj_set_flex_flow(s_hits, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(s_hits, 12, 0);
    lv_obj_set_style_pad_row(s_hits, 8, 0);
    lv_obj_set_style_radius(s_hits, 16, 0);
    lv_obj_set_scrollable(s_hits, true);
    lv_obj_set_scrollbar_mode(s_hits, LV_SCROLLBAR_MODE_AUTO);
    s_geo_seen = weather_geocode_seq();
    ui_label(s_hits, "Type a city, then Search.", &ui_font_dm_11, COL_MUTED);

    lv_obj_set_clickable(lv_layer_top(), false);
    s_kb = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(s_kb, 480, 200);
    lv_obj_align(s_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    ui_style_keyboard(s_kb);
    lv_obj_set_clickable(s_kb, true);
    lv_obj_add_event_cb(s_kb, on_search, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(s_kb, on_city_kb_cancel, LV_EVENT_CANCEL, NULL);
    hide_city_keyboard();
}

static void exit_settings(void)
{
    if (s_kb != NULL) {
        lv_obj_delete(s_kb);
        s_kb = NULL;
    }
    s_ta = NULL;
    s_hits = NULL;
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
