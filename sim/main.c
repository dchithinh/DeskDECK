#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "weather/weather.h"

#include "lvgl.h"
#include <stdio.h>

#define SIM_HOR 480
#define SIM_VER 480

int main(int argc, char **argv)
{
    lv_display_t *disp;

    (void)argc;
    (void)argv;

    setvbuf(stdout, NULL, _IONBF, 0);

    lv_init();
    disp = lv_sdl_window_create(SIM_HOR, SIM_VER);
    if (disp == NULL) {
        return 1;
    }
    lv_sdl_window_set_title(disp, "DeskDECK simulator");
    lv_sdl_window_set_resizeable(disp, false);
    (void)lv_sdl_mouse_create();
    (void)lv_sdl_mousewheel_create();
    (void)lv_sdl_keyboard_create();

    board_init();
    (void)board_display_start();
    hw_init();
    deck_init();
    weather_init();
    ui_init();

    while (lv_sdl_window_get_window(disp) != NULL) {
        uint32_t delay = lv_timer_handler();
        if (delay == LV_NO_TIMER_READY) {
            delay = 5;
        }
        if (delay > 16) {
            delay = 16;
        }
        lv_delay_ms(delay);
    }
    return 0;
}
