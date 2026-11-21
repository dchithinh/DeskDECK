#ifndef WEATHER_WEATHER_H
#define WEATHER_WEATHER_H

#include "deck/deck.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WEATHER_GEOCODE_MAX 6

typedef enum {
    WEATHER_KIND_SUN = 0,
    WEATHER_KIND_CLOUD,
    WEATHER_KIND_RAIN,
    WEATHER_KIND_STORM,
    WEATHER_KIND_SNOW,
} weather_kind_t;

typedef struct {
    char name[DECK_WEATHER_PLACE_LEN];
    float lat;
    float lon;
} weather_geocode_hit_t;

bool weather_parse_forecast(const char *json, deck_weather_attr_t *out);
int weather_format_forecast_url(char *buf, size_t cap, float lat, float lon);
bool weather_parse_geocode(const char *json, weather_geocode_hit_t *hits, uint8_t cap,
                           uint8_t *count);
bool weather_query_matches(const char *name, const char *query);
bool weather_apply_forecast_json(deck_id_t id, const char *json);
void weather_init(void);
void weather_on_wifi(bool connected);
void weather_on_wifi_state(deck_wifi_state_t state);
bool weather_should_queue_on_view(bool place_set, bool live);
bool weather_forecast_pending(void);
uint32_t weather_forecast_request_seq(void);
void weather_geocode_request(const char *query);
bool weather_geocode_busy(void);
uint32_t weather_geocode_seq(void);
uint8_t weather_geocode_copy(weather_geocode_hit_t *hits, uint8_t cap);
void weather_request_forecast(void);
bool weather_should_fetch_forecast(bool pending, bool wifi_up, int64_t last_ms, int64_t now_ms);
weather_kind_t weather_kind_from_code(uint16_t code);
uint32_t weather_kind_orb_color(weather_kind_t kind);
uint32_t weather_kind_orb_color_for(weather_kind_t kind, bool is_day);
const char *weather_kind_label(weather_kind_t kind);

#ifdef UI_SIM
void weather_mock_set_forecast(const char *json);
void weather_mock_set_geocode(const char *json);
bool weather_fetch_once(deck_id_t id);
#endif

#ifdef __cplusplus
}
#endif

#endif
