#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "ui_priv.h"
#include "ui_sm.h"

#include "lvgl.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#define W 480
#define H 480
static uint8_t s_buf[W * H * 4];

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px)
{
    (void)area; (void)px;
    lv_display_flush_ready(disp);
}

static bool g_drag;
static int g_step;

static int g_x0, g_dxs;
static int g_y0, g_dys;
static bool g_vert;

static void sim_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->point.x = (int32_t)(g_vert ? g_x0 : (g_x0 + g_step * g_dxs));
    data->point.y = (int32_t)(g_vert ? (g_y0 + g_step * g_dys) : 240);
    data->state = g_drag ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

/* drag from x0 by step*12 pixels, then release */
static void do_drag_v(int y0, int dys)
{
    g_vert = true; g_x0 = 240; g_y0 = y0; g_dys = dys; g_drag = true;
    for (g_step = 0; g_step < 12; g_step++) { lv_tick_inc(20); (void)lv_timer_handler(); }
    g_drag = false;
    for (int k = 0; k < 12; k++) { lv_tick_inc(20); (void)lv_timer_handler(); }
    g_vert = false;
}

static void shot(const char *path)
{
    lv_refr_now(NULL);
    FILE *f = fopen(path, "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W*H; i++) { fputc(s_buf[i*4+2],f); fputc(s_buf[i*4+1],f); fputc(s_buf[i*4+0],f); }
    fclose(f);
}

static void do_drag(int x0, int dxs)
{
    g_vert = false; g_x0 = x0; g_dxs = dxs; g_drag = true;
    for (g_step = 0; g_step < 12; g_step++) { lv_tick_inc(20); (void)lv_timer_handler(); }
    g_drag = false;
    for (int k = 0; k < 12; k++) { lv_tick_inc(20); (void)lv_timer_handler(); }
}

static void pump(int n)
{
    for (int i = 0; i < n; i++) {
        lv_tick_inc(33);
        (void)lv_timer_handler();
    }
    lv_obj_update_layout(lv_screen_active());
}

static void settle(void)
{
    lv_obj_t *c = ui_content();
    if (c != NULL) {
        lv_obj_set_style_opa(c, LV_OPA_COVER, 0);
        lv_obj_set_style_translate_x(c, 0, 0);
        lv_obj_set_style_translate_y(c, 0, 0);
        lv_obj_set_style_transform_scale(c, LV_SCALE_NONE, 0);
    }
    lv_obj_invalidate(lv_screen_active());
    pump(8);
}

int main(int argc, char **argv)
{
    const char *scr = argc > 1 ? argv[1] : "home";
    const char *out = argc > 2 ? argv[2] : "/home/claude/shots/fw.ppm";
    int steps = argc > 3 ? atoi(argv[3]) : 0;
    lv_display_t *disp;

    lv_init();
    disp = lv_display_create(W, H);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(disp, s_buf, NULL, sizeof(s_buf), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, flush_cb);

    {
        lv_indev_t *in = lv_indev_create();
        lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(in, sim_read_cb);
        lv_indev_set_display(in, disp);
    }
    board_init();
    (void)board_display_start();
    hw_init();
    deck_init();
    weather_init();
    ui_init();
    pump(30);

    if (strcmp(scr, "crew") == 0) {
        ui_sm_post(EVENT_OPEN_CREW);
        pump(40);
        /* simulate swiping to a poster index by nudging the state machine via taps is
           not available headless; 'steps' advances by re-posting is not possible either,
           so we only render idx 0 here. */
        (void)steps;
    }
    if (strcmp(scr, "bench") == 0) {
        struct timespec t0, t1;
        double ms;
        int n = 40;
        settle(); pump(10);
        do_drag(380, -24);                 /* -> crew */
        pump(30);
        /* hold a drag half-way between two posters: every visible poster is
           scaled + faded, the worst case for the renderer */
        g_vert = false; g_x0 = 300; g_dxs = -6; g_drag = true;
        for (g_step = 0; g_step < 12; g_step++) { lv_tick_inc(20); (void)lv_timer_handler(); }
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int k = 0; k < n; k++) {
            lv_obj_invalidate(lv_screen_active());
            lv_refr_now(NULL);
        }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        g_drag = false;
        ms = ((t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_nsec - t0.tv_nsec) / 1e6) / n;
        printf("CREW drag frame: %.2f ms\n", ms);

        ui_sm_post(EVENT_OPEN_HOME); pump(40); settle(); pump(5);
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int k = 0; k < n; k++) { lv_obj_invalidate(lv_screen_active()); lv_refr_now(NULL); }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        ms = ((t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_nsec - t0.tv_nsec) / 1e6) / n;
        printf("HOME  full frame: %.2f ms\n", ms);
        return 0;
    }
    if (strcmp(scr, "swipe") == 0) {
        settle(); pump(10);
        printf("before swipe: state=%d (STATE_HOME=%d)\n", (int)ui_sm_state(), (int)STATE_HOME);
        do_drag(380, -24);
        printf("home R->L  -> state=%d (want CREW=%d)\n", (int)ui_sm_state(), (int)STATE_CREW);
        pump(25); shot("/home/claude/shots/ring_idx0.ppm");
        /* a hard flick: 12 steps x 30px in 12x10ms */
        g_vert = false; g_x0 = 420; g_dxs = -30; g_drag = true;
        for (g_step = 0; g_step < 12; g_step++) { lv_tick_inc(10); (void)lv_timer_handler(); }
        g_drag = false;
        for (int k = 0; k < 40; k++) { lv_tick_inc(20); (void)lv_timer_handler(); }
        shot("/home/claude/shots/ring_flick.ppm");
        printf("hard flick -> still CREW=%d\n", (int)ui_sm_state());
        do_drag_v(150, 14);
        printf("swipe down -> state=%d (want HOME=%d)\n", (int)ui_sm_state(), (int)STATE_HOME);
        pump(30);
        lv_refr_now(NULL);
        FILE *ff = fopen(out, "wb"); fprintf(ff, "P6\n%d %d\n255\n", W, H);
        for (int i = 0; i < W*H; i++) { fputc(s_buf[i*4+2],ff); fputc(s_buf[i*4+1],ff); fputc(s_buf[i*4+0],ff); }
        fclose(ff);
        return 0;
    }
    if (strcmp(scr, "anim2") == 0) {
        /* crew -> focus -> home, capturing each entry animation */
        settle(); pump(10);
        ui_sm_post(EVENT_OPEN_CREW); pump(30); settle(); pump(5);
        ui_sm_post(EVENT_OPEN_FOCUS);
        for (int f = 0; f < 4; f++) {
            char path[256];
            lv_tick_inc(70); (void)lv_timer_handler(); lv_refr_now(NULL);
            snprintf(path, sizeof(path), "%s.a%d.ppm", out, f);
            FILE *ff = fopen(path, "wb"); fprintf(ff, "P6\n%d %d\n255\n", W, H);
            for (int i = 0; i < W*H; i++) { fputc(s_buf[i*4+2],ff); fputc(s_buf[i*4+1],ff); fputc(s_buf[i*4+0],ff); }
            fclose(ff);
        }
        pump(20);
        ui_sm_post(EVENT_OPEN_HOME);
        for (int f = 0; f < 4; f++) {
            char path[256];
            lv_tick_inc(70); (void)lv_timer_handler(); lv_refr_now(NULL);
            snprintf(path, sizeof(path), "%s.b%d.ppm", out, f);
            FILE *ff = fopen(path, "wb"); fprintf(ff, "P6\n%d %d\n255\n", W, H);
            for (int i = 0; i < W*H; i++) { fputc(s_buf[i*4+2],ff); fputc(s_buf[i*4+1],ff); fputc(s_buf[i*4+0],ff); }
            fclose(ff);
        }
        printf("anim2 frames written\n");
        return 0;
    }
    if (strcmp(scr, "anim") == 0) {
        /* home -> crew, capturing the entry animation frame by frame */
        settle();
        pump(10);
        ui_sm_post(EVENT_OPEN_CREW);
        for (int f = 0; f < 8; f++) {
            char path[256];
            lv_tick_inc(60);
            (void)lv_timer_handler();
            lv_refr_now(NULL);
            snprintf(path, sizeof(path), "%s.%d.ppm", out, f);
            FILE *ff = fopen(path, "wb");
            fprintf(ff, "P6\n%d %d\n255\n", W, H);
            for (int i = 0; i < W * H; i++) {
                fputc(s_buf[i*4+2], ff); fputc(s_buf[i*4+1], ff); fputc(s_buf[i*4+0], ff);
            }
            fclose(ff);
        }
        printf("anim frames written\n");
        return 0;
    }
    settle();
    pump(20);
    lv_refr_now(NULL);

    FILE *f = fopen(out, "wb");
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W * H; i++) {
        /* XRGB8888 little-endian: bytes B,G,R,X */
        uint8_t b = s_buf[i*4+0], g = s_buf[i*4+1], r = s_buf[i*4+2];
        fputc(r, f); fputc(g, f); fputc(b, f);
    }
    fclose(f);
    printf("wrote %s (state=%d)\n", out, (int)ui_sm_state());
    return 0;
}
