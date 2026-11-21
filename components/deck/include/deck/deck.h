#ifndef DECK_DECK_H
#define DECK_DECK_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DECK_SSID_LEN 32
#define DECK_WIFI_AP_MAX 6
#define DECK_WIFI_SAVED_MAX 4
#define DECK_WIFI_PASS_LEN 64
#define DECK_TRACK_LEN 32
#define DECK_ARTIST_LEN 32
#define DECK_GREET_LEN 24
#define DECK_NAME_LEN 24
#define DECK_CAMERA_HOST_LEN 64
#define DECK_CAMERA_PATH_LEN 96
#define DECK_CAMERA_USER_LEN 32
#define DECK_CAMERA_PASS_LEN 64
#define DECK_OBJ_MAX 16
#define DECK_ID_NONE 0
/* Civil time before 2020-01-01 UTC is untrusted (epoch / empty RTC). */
#define DECK_TIME_MIN_VALID 1577836800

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
    DECK_TYPE_CAMERA,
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
    DECK_ACT_FORGET_WIFI,
    DECK_ACT_SET_SLEEP,
    DECK_ACT_SET_IDLE,
    DECK_ACT_TOGGLE_NIGHT_DIM,
    DECK_ACT_FOCUS_SET_DURATION,
    DECK_ACT_FOCUS_SET_DAILY_GOAL,
    DECK_ACT_FOCUS_SET_AUTO_BREAK,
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

#define DECK_FOCUS_WEEK_DAYS 7
#define DECK_FOCUS_RECENTS 3

typedef enum {
    DECK_FOCUS_WORK = 0,
    DECK_FOCUS_SHORT_BREAK,
    DECK_FOCUS_LONG_BREAK,
} deck_focus_phase_t;

typedef struct {
    uint8_t work_min;
    uint16_t daily_goal_min;
    bool auto_start_breaks;
} deck_focus_settings_t;

typedef struct {
    uint16_t remain_s;
    uint16_t len_s;
    deck_focus_phase_t phase;
    bool run;
} deck_focus_timer_t;

typedef struct {
    uint32_t date_key;
    uint16_t minutes;
    uint16_t sessions;
    uint8_t best_minutes;
    uint16_t best_hhmm;
} deck_focus_day_t;

typedef struct {
    uint32_t date_key;
    uint16_t hhmm;
    uint8_t minutes;
} deck_focus_recent_t;

typedef struct {
    uint32_t week_key;
    deck_focus_day_t days[DECK_FOCUS_WEEK_DAYS];
    deck_focus_recent_t recent[DECK_FOCUS_RECENTS];
    uint8_t recent_count;
    uint8_t cycle_position;
} deck_focus_history_t;

typedef struct {
    deck_focus_settings_t settings;
    deck_focus_timer_t timer;
    deck_focus_history_t history;
} deck_focus_attr_t;

#define DECK_WEATHER_PLACE_LEN 48
#define DECK_WEATHER_DAYS 7

typedef struct {
    uint32_t date_key;
    int8_t high_c;
    int8_t low_c;
    uint16_t code;
} deck_weather_day_t;

typedef struct {
    char place[DECK_WEATHER_PLACE_LEN];
    float lat;
    float lon;
    bool live;
    int16_t temp_c;
    int16_t feels_c;
    uint8_t humidity;
    uint8_t wind_kmh;
    uint16_t code;
    bool is_day;
    deck_weather_day_t days[DECK_WEATHER_DAYS];
} deck_weather_attr_t;

typedef struct {
    char host[DECK_CAMERA_HOST_LEN];
    uint16_t port;
    char path[DECK_CAMERA_PATH_LEN];
    char username[DECK_CAMERA_USER_LEN];
    char password[DECK_CAMERA_PASS_LEN];
} deck_camera_config_t;

typedef struct {
    deck_camera_config_t config;
} deck_camera_attr_t;

typedef struct {
    char ssid[DECK_SSID_LEN];
    char pass[DECK_WIFI_PASS_LEN];
} deck_wifi_login_t;

typedef struct {
    char ssid[DECK_SSID_LEN];
    int8_t rssi;
    bool open;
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
    uint8_t saved_count;
    deck_wifi_login_t saved[DECK_WIFI_SAVED_MAX];
    char last_ssid[DECK_SSID_LEN];
    char pending_pass[DECK_WIFI_PASS_LEN];
} deck_settings_wifi_t;

typedef struct {
    uint8_t pct;
} deck_settings_battery_t;

typedef struct {
    uint8_t min;
    bool night_dim;
} deck_settings_sleep_t;

typedef struct {
    uint8_t min;
} deck_settings_idle_t;

typedef struct {
    deck_settings_display_t display;
    deck_settings_time_t time;
    deck_settings_wifi_t wifi;
    deck_settings_battery_t battery;
    deck_settings_sleep_t sleep;
    deck_settings_idle_t idle;
} deck_settings_attr_t;

typedef struct {
    deck_id_t id;
    deck_type_t type;
    uint32_t seq;
    char name[DECK_NAME_LEN];
    char room[DECK_NAME_LEN];
    bool pinned;
    union {
        deck_light_attr_t light;
        deck_fan_attr_t fan;
        deck_climate_attr_t climate;
        deck_player_attr_t player;
        deck_focus_attr_t focus;
        deck_weather_attr_t weather;
        deck_settings_attr_t settings;
        deck_camera_attr_t camera;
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
/* Create with room grouping and dashboard pinned flag */
deck_id_t deck_create_ext(deck_type_t type, const char *name, const char *room, bool pinned);
/* First instance of this type, or 0. */
deck_id_t deck_find(deck_type_t type);
deck_id_t deck_find_by_name(deck_type_t type, const char *name);

const char *deck_type_to_str(deck_type_t type);
deck_type_t deck_type_from_str(const char *str);
bool deck_wifi_login_known(const char *ssid);
void deck_wifi_boot_reconnect(void);
bool deck_camera_config_validate(const deck_camera_config_t *cfg);
bool deck_camera_set_config(deck_id_t id, const deck_camera_config_t *cfg);
bool deck_camera_set_name(deck_id_t id, const char *name);
bool deck_weather_set_place(deck_id_t id, const char *place, float lat, float lon);
bool deck_weather_apply_snapshot(deck_id_t id, const deck_weather_attr_t *snap);
void deck_weather_invalidate(deck_id_t id);

uint32_t deck_seq(void);
bool deck_get_obj(deck_id_t id, deck_obj_t *out);
uint8_t deck_get_all(deck_obj_t *out_arr, uint8_t max_count);
uint8_t deck_get_by_room(const char *room, deck_obj_t *out_arr, uint8_t max_count);
uint8_t deck_get_pinned(deck_obj_t *out_arr, uint8_t max_count);
uint8_t deck_get_pinned_ids(deck_id_t *out_ids, uint8_t max_count);
bool deck_set_pinned(deck_id_t id, bool pinned);
bool deck_delete(deck_id_t id);
void deck_sync_notify(void);
void deck_restore_objects(const deck_obj_t *objs, uint8_t count);
uint32_t deck_focus_date_key(time_t now);
uint32_t deck_focus_week_key(time_t now);
bool deck_focus_week_days(uint32_t week_key, uint32_t out_days[DECK_FOCUS_WEEK_DAYS]);

/* 1. Outbound / Local User Action (Updates RAM + queues to Hub Outbox) */
bool deck_action(deck_id_t id, deck_act_t act, const deck_act_arg_t *arg);

/* 2. Inbound / Remote Server Ingest (Updates RAM from Hub/MQTT with sequence guard, zero echo) */
bool deck_ingest(deck_id_t id, const deck_obj_t *patch);

/* Ergonomic action helpers for UI code */
static inline bool deck_act_toggle(deck_id_t id)
{
    return deck_action(id, DECK_ACT_TOGGLE_ON, 0);
}

static inline bool deck_act_u8(deck_id_t id, deck_act_t act, uint8_t val)
{
    deck_act_arg_t a = { .u8 = val };
    return deck_action(id, act, &a);
}

static inline bool deck_act_bool(deck_id_t id, deck_act_t act, bool val)
{
    deck_act_arg_t a = { .b = val };
    return deck_action(id, act, &a);
}

#ifdef __cplusplus
}
#endif

#endif
