/* Tapping the screen makes a short click.  LVGL input devices raise no press
   event of their own, so the UI watches the state; this checks that the edge
   is caught once per tap and does not repeat while the finger stays down. */

#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "weather/weather.h"

#include "lvgl.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define W 480
#define H 480

extern int sim_beep_count(void);

static uint8_t s_buf[W * H * 4];
static bool s_down;

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px)
{
    (void)area;
    (void)px;
    lv_display_flush_ready(disp);
}

static void read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->point.x = 240;
    data->point.y = 240;
    data->state = s_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void pump(int n)
{
    for (int i = 0; i < n; i++) {
        lv_tick_inc(20);
        (void)lv_timer_handler();
    }
}

static void require(bool ok, const char *what)
{
    if (!ok) {
        printf("[FAIL] %s\n", what);
        exit(1);
    }
}

int main(void)
{
    lv_display_t *disp;
    lv_indev_t *indev;
    int before;

    lv_init();
    disp = lv_display_create(W, H);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(disp, s_buf, NULL, sizeof(s_buf), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, flush_cb);

    indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, read_cb);
    lv_indev_set_display(indev, disp);

    board_init();
    (void)board_display_start();
    hw_init();
    deck_init();
    weather_init();
    ui_init();
    pump(20);

    require(sim_beep_count() == 0, "no click before anything is touched");

    s_down = true;
    pump(4);
    require(sim_beep_count() == 1, "touching the screen clicks once");

    pump(20);
    require(sim_beep_count() == 1, "holding the finger down does not click again");

    s_down = false;
    pump(4);
    require(sim_beep_count() == 1, "lifting the finger is silent");

    before = sim_beep_count();
    s_down = true;
    pump(4);
    require(sim_beep_count() == before + 1, "the next tap clicks again");

    printf("[PASS] Touch click sounds once per tap\n");
    return 0;
}
