#include "board/board.h"
#include "deck/deck.h"
#include "deck_storage_json.h"
#include "hal/hal.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");
    assert(board_init());
    assert(board_display_start());
    assert(hw_init());
    deck_init();

    {
        deck_id_t wid = deck_create(DECK_TYPE_WEATHER, "Weather");
        deck_obj_t object;
        deck_obj_t restored[1] = {{0}};
        hw_persisted_settings_t settings = { .version = HW_STORAGE_VERSION };
        hw_persisted_settings_t loaded_settings;
        char json[DECK_STORAGE_JSON_BUF_MAX];
        uint8_t count = 0;
        deck_weather_attr_t snap = {0};

        assert(wid != DECK_ID_NONE);
        assert(deck_get_obj(wid, &object));
        assert(!object.attr.weather.live);
        assert(object.attr.weather.place[0] == '\0');

        assert(deck_weather_set_place(wid, "Ho Chi Minh City", 10.823f, 106.6297f));
        assert(deck_get_obj(wid, &object));
        assert(strcmp(object.attr.weather.place, "Ho Chi Minh City") == 0);
        assert(object.attr.weather.lat > 10.8f && object.attr.weather.lat < 10.9f);
        assert(!object.attr.weather.live);

        snap.temp_c = 32;
        snap.feels_c = 34;
        snap.humidity = 70;
        snap.wind_kmh = 12;
        snap.code = 2;
        snap.days[0].date_key = 20261120;
        snap.days[0].high_c = 32;
        snap.days[0].low_c = 24;
        snap.days[0].code = 2;
        assert(deck_weather_apply_snapshot(wid, &snap));
        assert(deck_get_obj(wid, &object));
        assert(object.attr.weather.live);
        assert(object.attr.weather.temp_c == 32);

        assert(deck_storage_to_json(&settings, &object, 1, json, sizeof(json)) > 0);
        assert(strstr(json, "Ho Chi Minh City") != NULL);
        assert(strstr(json, "\"live\"") == NULL);

        assert(deck_storage_from_json(json, &loaded_settings, restored, 1, &count));
        assert(count == 1);
        assert(strcmp(restored[0].attr.weather.place, "Ho Chi Minh City") == 0);
        assert(!restored[0].attr.weather.live);
        assert(restored[0].attr.weather.temp_c == 0);

        assert(deck_weather_apply_snapshot(wid, &snap));
        deck_weather_invalidate(wid);
        assert(deck_get_obj(wid, &object));
        assert(!object.attr.weather.live);
    }

    printf("Weather backend tests passed\n");
    return 0;
}
