#include "board/board.h"
#include "deck/deck.h"
#include "hal/hal.h"
#include "weather/weather.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const char k_forecast[] =
    "{"
    "\"current\":{"
    "\"temperature_2m\":32.4,"
    "\"apparent_temperature\":34.1,"
    "\"relative_humidity_2m\":70,"
    "\"wind_speed_10m\":12.3,"
    "\"weather_code\":2"
    "},"
    "\"daily\":{"
    "\"time\":[\"2026-11-20\",\"2026-11-21\",\"2026-11-22\","
    "\"2026-11-23\",\"2026-11-24\",\"2026-11-25\",\"2026-11-26\"],"
    "\"temperature_2m_max\":[32.0,31.0,30.0,29.0,28.0,27.0,26.0],"
    "\"temperature_2m_min\":[24.0,23.0,22.0,21.0,20.0,19.0,18.0],"
    "\"weather_code\":[2,3,61,80,95,0,1]"
    "}"
    "}";

static const char k_geocode[] =
    "{"
    "\"results\":["
    "{\"name\":\"Ho Chi Minh City\",\"latitude\":10.823,\"longitude\":106.6297},"
    "{\"name\":\"Hanoi\",\"latitude\":21.0285,\"longitude\":105.8542}"
    "]"
    "}";

int main(void)
{
    deck_weather_attr_t snap = {0};
    weather_geocode_hit_t hits[WEATHER_GEOCODE_MAX];
    uint8_t n = 0;

    assert(weather_parse_forecast(k_forecast, &snap));
    assert(snap.temp_c == 32);
    assert(snap.feels_c == 34);
    assert(snap.humidity == 70);
    assert(snap.wind_kmh == 12);
    assert(snap.code == 2);
    assert(snap.is_day);
    assert(snap.days[0].date_key == 20261120);
    assert(snap.days[0].high_c == 32);
    assert(snap.days[0].low_c == 24);
    assert(snap.days[6].date_key == 20261126);
    assert(snap.days[6].high_c == 26);
    assert(snap.days[6].code == 1);
    assert(!weather_parse_forecast("{", &snap));
    assert(!weather_parse_forecast("{\"current\":{}}", &snap));
    {
        static const char k_night[] =
            "{"
            "\"current\":{"
            "\"temperature_2m\":27.0,"
            "\"apparent_temperature\":28.0,"
            "\"relative_humidity_2m\":70,"
            "\"wind_speed_10m\":8.0,"
            "\"weather_code\":0,"
            "\"is_day\":0"
            "},"
            "\"daily\":{"
            "\"time\":[\"2026-11-20\",\"2026-11-21\",\"2026-11-22\","
            "\"2026-11-23\",\"2026-11-24\",\"2026-11-25\",\"2026-11-26\"],"
            "\"temperature_2m_max\":[32.0,31.0,30.0,29.0,28.0,27.0,26.0],"
            "\"temperature_2m_min\":[24.0,23.0,22.0,21.0,20.0,19.0,18.0],"
            "\"weather_code\":[0,3,61,80,95,0,1]"
            "}"
            "}";

        memset(&snap, 0, sizeof(snap));
        assert(weather_parse_forecast(k_night, &snap));
        assert(snap.code == 0);
        assert(!snap.is_day);
    }

    memset(hits, 0, sizeof(hits));
    assert(weather_parse_geocode(k_geocode, hits, WEATHER_GEOCODE_MAX, &n));
    assert(n == 2);
    assert(strcmp(hits[0].name, "Ho Chi Minh City") == 0);
    assert(hits[0].lat > 10.8f && hits[0].lat < 10.9f);
    assert(strcmp(hits[1].name, "Hanoi") == 0);
    assert(!weather_parse_geocode("{\"results\":[]}", hits, WEATHER_GEOCODE_MAX, &n));
    {
        static const char k_open_meteo[] =
            "{\"results\":[{\"id\":1566083,\"name\":\"Ho Chi Minh City\","
            "\"latitude\":10.82302,\"longitude\":106.62965,\"elevation\":7.0,"
            "\"feature_code\":\"PPL\",\"country_code\":\"VN\",\"admin1_id\":13494358,"
            "\"timezone\":\"Asia/Ho_Chi_Minh\",\"population\":14002598,"
            "\"country_id\":1562822,\"country\":\"Vietnam\","
            "\"admin1\":\"Ho Chi Minh City (HCMC)\"}],\"generationtime_ms\":0.28777122}";

        memset(hits, 0, sizeof(hits));
        n = 0;
        assert(weather_parse_geocode(k_open_meteo, hits, WEATHER_GEOCODE_MAX, &n));
        assert(n == 1);
        assert(strcmp(hits[0].name, "Ho Chi Minh City") == 0);
        assert(hits[0].lat > 10.8f && hits[0].lat < 10.9f);
    }
    assert(weather_query_matches("Ho Chi Minh City", "Ho Chi Minh"));
    assert(weather_query_matches("Ho Chi Minh City", "ho chi minh"));
    assert(weather_query_matches("Ho Chi Minh City", " HO CHI MINH "));
    assert(!weather_query_matches("Hanoi", "Ho Chi Minh"));
    assert(!weather_should_fetch_forecast(true, false, 0, 0));
    assert(!weather_should_fetch_forecast(false, false, 0, 1000));
    assert(!weather_should_fetch_forecast(false, true, 0, 1000));
    assert(weather_should_fetch_forecast(true, true, 0, 0));
    assert(!weather_should_fetch_forecast(true, true, 1000, 1200));
    assert(weather_should_fetch_forecast(true, true, 1000, 1000 + 30000));
    assert(!weather_should_fetch_forecast(false, true, 1000, 1000 + 30000));
    assert(weather_should_fetch_forecast(false, true, 1000, 1000 + 20 * 60 * 1000));
    {
        static const char k_open_meteo_forecast[] =
            "{\"latitude\":10.79,\"longitude\":106.63,"
            "\"current_units\":{\"temperature_2m\":\"C\"},"
            "\"current\":{\"time\":\"2026-11-21T15:15\",\"interval\":900,"
            "\"temperature_2m\":33.5,\"relative_humidity_2m\":46,"
            "\"apparent_temperature\":36.5,\"weather_code\":2,"
            "\"wind_speed_10m\":6.9},"
            "\"daily\":{\"time\":[\"2026-11-21\",\"2026-11-22\",\"2026-11-23\","
            "\"2026-11-24\",\"2026-11-25\",\"2026-11-26\",\"2026-11-27\"],"
            "\"weather_code\":[51,51,53,80,51,51,53],"
            "\"temperature_2m_max\":[34.2,35.4,35.2,34.0,34.0,33.4,33.9],"
            "\"temperature_2m_min\":[25.0,25.4,26.0,25.6,25.2,24.9,25.0]}}";

        memset(&snap, 0, sizeof(snap));
        assert(weather_parse_forecast(k_open_meteo_forecast, &snap));
        assert(snap.temp_c == 34);
        assert(snap.humidity == 46);
        assert(snap.is_day);
        assert(snap.days[0].date_key == 20261121);
    }
    {
        char url[384];

        assert(weather_format_forecast_url(url, sizeof(url), 10.823f, 106.6297f) > 0);
        assert(strstr(url, "is_day") != NULL);
    }

    weather_mock_set_geocode(k_geocode);
    weather_geocode_request("ho chi minh");
    assert(!weather_geocode_busy());
    n = weather_geocode_copy(hits, WEATHER_GEOCODE_MAX);
    assert(n == 1);
    assert(strcmp(hits[0].name, "Ho Chi Minh City") == 0);

    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");
    assert(board_init());
    assert(board_display_start());
    assert(hw_init());
    deck_init();

    {
        deck_id_t wid = deck_create(DECK_TYPE_WEATHER, "Weather");
        deck_obj_t object;

        assert(wid != DECK_ID_NONE);
        assert(deck_weather_set_place(wid, "Ho Chi Minh City", 10.823f, 106.6297f));
        weather_mock_set_forecast(k_forecast);
        assert(weather_fetch_once(wid));
        assert(deck_get_obj(wid, &object));
        assert(object.attr.weather.live);
        assert(object.attr.weather.temp_c == 32);
        assert(strcmp(object.attr.weather.place, "Ho Chi Minh City") == 0);

        weather_on_wifi(false);
        assert(deck_get_obj(wid, &object));
        assert(!object.attr.weather.live);

        weather_mock_set_forecast(k_forecast);
        assert(weather_fetch_once(wid));
        assert(deck_get_obj(wid, &object));
        assert(object.attr.weather.live);
        weather_on_wifi_state(DECK_WIFI_STATE_CONNECTING);
        assert(deck_get_obj(wid, &object));
        assert(object.attr.weather.live);
        weather_on_wifi_state(DECK_WIFI_STATE_FAIL);
        assert(deck_get_obj(wid, &object));
        assert(!object.attr.weather.live);
        assert(weather_should_queue_on_view(true, false));
        assert(!weather_should_queue_on_view(true, true));
        assert(!weather_should_queue_on_view(false, false));
    }

    printf("Weather fetch tests passed\n");
    return 0;
}
