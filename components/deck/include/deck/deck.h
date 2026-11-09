#ifndef DECK_DECK_H
#define DECK_DECK_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DECK_SSID_LEN 32
#define DECK_WIFI_AP_MAX 6
#define DECK_TRACK_LEN 32
#define DECK_ARTIST_LEN 32
#define DECK_GREET_LEN 24
#define DECK_NAME_LEN 24
#define DECK_OBJ_MAX 16
#define DECK_ID_NONE 0

typedef uint8_t deck_id_t;

typedef enum {
    DECK_TYPE_NONE = 0,
    DECK_TYPE_LIGHT,
    DECK_TYPE_FAN,
    DECK_TYPE_CLIMATE,
    DECK_TYPE_PLAYER,
    DECK_TYPE_FOCUS,
    DECK_TYPE_WEATHER,
    DECK_TYPE_SETTINGS,
} deck_type_t;

typedef enum {
    DECK_ACT_NONE = 0,
    DECK_ACT_TOGGLE_ON,
    DECK_ACT_SET_ON,
    DECK_ACT_SET_BRIGHTNESS,
    DECK_ACT_SET_SPEED,
    DECK_ACT_SET_WING,
    DECK_ACT_NUDGE_TARGET,
    DECK_ACT_SET_TARGET,
    DECK_ACT_TOGGLE_PLAY,
    DECK_ACT_SKIP,
    DECK_ACT_SET_MINUTES,
    DECK_ACT_TOGGLE_RUN,
    DECK_ACT_PAUSE,
    DECK_ACT_RESET,
    DECK_ACT_SKIP_S,
    DECK_ACT_SET_BACKLIGHT,
    DECK_ACT_EVENING,
    DECK_ACT_SCAN_WIFI,
    DECK_ACT_SELECT_WIFI,
    DECK_ACT_CONNECT_WIFI,
    DECK_ACT_SET_SLEEP,
    DECK_ACT_TOGGLE_NIGHT_DIM,
} deck_act_t;

typedef struct {
    bool on;
    uint8_t brightness_pct;
} deck_light_attr_t;

typedef struct {
    bool on;
    uint8_t speed;
    uint8_t wing;
} deck_fan_attr_t;

typedef struct {
    int temp_c;
    int target_c;
} deck_climate_attr_t;

typedef struct {
    bool playing;
    char track[DECK_TRACK_LEN];
    char artist[DECK_ARTIST_LEN];
    uint16_t pos_s;
    uint16_t len_s;
} deck_player_attr_t;

typedef struct {
    uint16_t remain_s;
    uint16_t len_s;
    bool run;
} deck_focus_attr_t;

typedef struct {
    int temp_c;
} deck_weather_attr_t;

typedef struct {
    char ssid[DECK_SSID_LEN];
    int8_t rssi;
} deck_wifi_ap_t;

typedef enum {
    DECK_WIFI_STATE_DISCONNECTED = 0,
    DECK_WIFI_STATE_CONNECTING,
    DECK_WIFI_STATE_CONNECTED,
    DECK_WIFI_STATE_AUTH_FAIL,
    DECK_WIFI_STATE_FAIL,
} deck_wifi_state_t;

typedef struct {
    uint8_t backlight_pct;
} deck_settings_display_t;

typedef struct {
    uint8_t hour;
    uint8_t minute;
    char greeting[DECK_GREET_LEN];
} deck_settings_time_t;

typedef struct {
    bool on;
    deck_wifi_state_t state;
    char ssid[DECK_SSID_LEN];
    uint8_t ap_count;
    deck_wifi_ap_t aps[DECK_WIFI_AP_MAX];
} deck_settings_wifi_t;

typedef struct {
    uint8_t pct;
} deck_settings_battery_t;

typedef struct {
    uint8_t min;
    bool night_dim;
} deck_settings_sleep_t;

typedef struct {
    deck_settings_display_t display;
    deck_settings_time_t time;
    deck_settings_wifi_t wifi;
    deck_settings_battery_t battery;
    deck_settings_sleep_t sleep;
} deck_settings_attr_t;

typedef struct {
    deck_id_t id;
    deck_type_t type;
    uint32_t seq;
    char name[DECK_NAME_LEN];
    union {
        deck_light_attr_t light;
        deck_fan_attr_t fan;
        deck_climate_attr_t climate;
        deck_player_attr_t player;
        deck_focus_attr_t focus;
        deck_weather_attr_t weather;
        deck_settings_attr_t settings;
    } attr;
} deck_obj_t;

typedef struct {
    int i;
    uint8_t u8;
    uint16_t u16;
    bool b;
    const char *s;
} deck_act_arg_t;

void deck_init(void);

/* Create instance for a catalog type. Same type+name returns the existing id. 0 = unsupported. */
deck_id_t deck_create(deck_type_t type, const char *name);
/* First instance of this type, or 0. */
deck_id_t deck_find(deck_type_t type);

uint32_t deck_seq(void);
bool deck_get_obj(deck_id_t id, deck_obj_t *out);
bool deck_action(deck_id_t id, deck_act_t act, const deck_act_arg_t *arg);

#ifdef __cplusplus
}
#endif

#endif
