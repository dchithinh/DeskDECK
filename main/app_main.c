#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "ui/ui.h"
#include "weather/weather.h"

void app_main(void)
{
    board_init();
    (void)board_display_start();
    hw_init();
    deck_init();
    weather_init();
    hw_backlight_set(80);
    ui_init();
}
