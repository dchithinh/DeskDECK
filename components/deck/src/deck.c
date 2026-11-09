#include "deck/deck.h"

#include "hal/hal.h"

#include <string.h>
#include <time.h>

#ifdef UI_SIM
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#endif

#define DECK_TICK_MS 200

static void copy_str(char *dst, size_t dst_n, const char *src)
{
    size_t i = 0;

    if (dst == NULL || dst_n == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    while (i + 1 < dst_n && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static deck_obj_t s_objs[DECK_OBJ_MAX];
static uint8_t s_count;
static uint32_t s_seq;
static deck_id_t s_next_id;
static time_t s_last_tick;

#ifdef UI_SIM
static CRITICAL_SECTION s_lock;
static HANDLE s_timer;
#else
static SemaphoreHandle_t s_lock;
static esp_timer_handle_t s_timer;
#endif

static void db_lock(void)
{
#ifdef UI_SIM
    EnterCriticalSection(&s_lock);
#else
    (void)xSemaphoreTakeRecursive(s_lock, portMAX_DELAY);
#endif
}

static void db_unlock(void)
{
#ifdef UI_SIM
    LeaveCriticalSection(&s_lock);
#else
    (void)xSemaphoreGiveRecursive(s_lock);
#endif
}

static void bump(void)
{
    s_seq++;
}

static bool type_known(deck_type_t type)
{
    switch (type) {
    case DECK_TYPE_LIGHT:
    case DECK_TYPE_FAN:
    case DECK_TYPE_CLIMATE:
    case DECK_TYPE_PLAYER:
    case DECK_TYPE_FOCUS:
    case DECK_TYPE_WEATHER:
    case DECK_TYPE_SETTINGS:
        return true;
    default:
        return false;
    }
}

static bool act_ok(deck_type_t type, deck_act_t act)
{
    switch (type) {
    case DECK_TYPE_LIGHT:
        return act == DECK_ACT_TOGGLE_ON || act == DECK_ACT_SET_ON ||
               act == DECK_ACT_SET_BRIGHTNESS;
    case DECK_TYPE_FAN:
        return act == DECK_ACT_TOGGLE_ON || act == DECK_ACT_SET_ON ||
               act == DECK_ACT_SET_SPEED || act == DECK_ACT_SET_WING;
    case DECK_TYPE_CLIMATE:
        return act == DECK_ACT_NUDGE_TARGET || act == DECK_ACT_SET_TARGET;
    case DECK_TYPE_PLAYER:
        return act == DECK_ACT_TOGGLE_PLAY || act == DECK_ACT_SKIP;
    case DECK_TYPE_FOCUS:
        return act == DECK_ACT_SET_MINUTES || act == DECK_ACT_TOGGLE_RUN ||
               act == DECK_ACT_PAUSE || act == DECK_ACT_RESET || act == DECK_ACT_SKIP_S;
    case DECK_TYPE_SETTINGS:
        return act == DECK_ACT_SET_BACKLIGHT || act == DECK_ACT_EVENING ||
               act == DECK_ACT_SCAN_WIFI || act == DECK_ACT_SELECT_WIFI ||
               act == DECK_ACT_CONNECT_WIFI || act == DECK_ACT_SET_SLEEP ||
               act == DECK_ACT_TOGGLE_NIGHT_DIM;
    case DECK_TYPE_WEATHER:
        return false;
    default:
        return false;
    }
}

static deck_obj_t *find_id(deck_id_t id)
{
    uint8_t i;

    if (id == DECK_ID_NONE) {
        return NULL;
    }
    for (i = 0; i < s_count; i++) {
        if (s_objs[i].id == id) {
            return &s_objs[i];
        }
    }
    return NULL;
}

static deck_obj_t *find_named(deck_type_t type, const char *name)
{
    uint8_t i;

    for (i = 0; i < s_count; i++) {
        if (s_objs[i].type == type &&
                strncmp(s_objs[i].name, name, DECK_NAME_LEN) == 0) {
            return &s_objs[i];
        }
    }
    return NULL;
}

static void deck_localtime(time_t now, struct tm *out)
{
#ifdef _WIN32
    struct tm *tmp = localtime(&now);

    if (tmp != NULL) {
        *out = *tmp;
    } else {
        memset(out, 0, sizeof(*out));
    }
#else
    localtime_r(&now, out);
#endif
}

static void fill_clock(uint8_t *hour, uint8_t *minute, char *greet, time_t now)
{
    struct tm tmv;

    deck_localtime(now, &tmv);
    *hour = (uint8_t)tmv.tm_hour;
    *minute = (uint8_t)tmv.tm_min;
    if (tmv.tm_hour < 12) {
        copy_str(greet, DECK_GREET_LEN, "Good morning");
    } else if (tmv.tm_hour < 18) {
        copy_str(greet, DECK_GREET_LEN, "Good afternoon");
    } else {
        copy_str(greet, DECK_GREET_LEN, "Good evening");
    }
}

static bool ssid_in_aps(const deck_settings_wifi_t *w, const char *ssid)
{
    uint8_t i;

    for (i = 0; i < w->ap_count; i++) {
        if (strncmp(w->aps[i].ssid, ssid, DECK_SSID_LEN) == 0) {
            return true;
        }
    }
    return false;
}

static bool scan_wifi_aps(deck_settings_wifi_t *w)
{
    hw_wifi_ap_t aps[DECK_WIFI_AP_MAX];
    uint8_t n = hw_wifi_scan(aps, DECK_WIFI_AP_MAX);
    bool changed = (n != w->ap_count);
    uint8_t i;

    w->ap_count = n;
    for (i = 0; i < n; i++) {
        if (strncmp(w->aps[i].ssid, aps[i].ssid, DECK_SSID_LEN) != 0 ||
                w->aps[i].rssi != aps[i].rssi) {
            changed = true;
        }
        copy_str(w->aps[i].ssid, DECK_SSID_LEN, aps[i].ssid);
        w->aps[i].rssi = aps[i].rssi;
    }
    if (n > 0 && !ssid_in_aps(w, w->ssid)) {
        copy_str(w->ssid, DECK_SSID_LEN, w->aps[0].ssid);
        w->on = false;
        changed = true;
    }
    return changed;
}

static void fill_defaults(deck_obj_t *o)
{
    time_t now;

    memset(&o->attr, 0, sizeof(o->attr));
    switch (o->type) {
    case DECK_TYPE_LIGHT:
        o->attr.light.on = true;
        o->attr.light.brightness_pct = 80;
        break;
    case DECK_TYPE_FAN:
        o->attr.fan.on = false;
        o->attr.fan.speed = 2;
        o->attr.fan.wing = 0;
        break;
    case DECK_TYPE_CLIMATE:
        o->attr.climate.temp_c = 23;
        o->attr.climate.target_c = 23;
        break;
    case DECK_TYPE_PLAYER:
        copy_str(o->attr.player.track, DECK_TRACK_LEN, "Slow Sunday");
        copy_str(o->attr.player.artist, DECK_ARTIST_LEN, "Lo-Fi Fruits Music");
        o->attr.player.pos_s = 102;
        o->attr.player.len_s = 198;
        break;
    case DECK_TYPE_FOCUS:
        o->attr.focus.len_s = 25 * 60;
        o->attr.focus.remain_s = 25 * 60;
        break;
    case DECK_TYPE_WEATHER:
        o->attr.weather.temp_c = 23;
        break;
    case DECK_TYPE_SETTINGS:
        if (!hw_clock_get(&now)) {
            now = time(NULL);
        }
        fill_clock(&o->attr.settings.time.hour, &o->attr.settings.time.minute,
                   o->attr.settings.time.greeting, now);
        o->attr.settings.display.backlight_pct = 80;
        o->attr.settings.wifi.on = true;
        o->attr.settings.wifi.state = DECK_WIFI_STATE_CONNECTED;
        copy_str(o->attr.settings.wifi.ssid, DECK_SSID_LEN, "Desk Network");
        (void)scan_wifi_aps(&o->attr.settings.wifi);
        o->attr.settings.battery.pct = 75;
        o->attr.settings.sleep.min = 10;
        o->attr.settings.sleep.night_dim = true;
        break;
    default:
        break;
    }
}

static uint8_t clamp_u8(uint8_t v, uint8_t lo, uint8_t hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static int clamp_int(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static bool act_light(deck_light_attr_t *a, deck_act_t act, const deck_act_arg_t *arg)
{
    uint8_t pct;

    switch (act) {
    case DECK_ACT_TOGGLE_ON:
        a->on = !a->on;
        return true;
    case DECK_ACT_SET_ON:
        if (a->on == arg->b) {
            return false;
        }
        a->on = arg->b;
        return true;
    case DECK_ACT_SET_BRIGHTNESS:
        pct = clamp_u8(arg->u8, 20, 100);
        if (a->brightness_pct == pct) {
            return false;
        }
        a->brightness_pct = pct;
        return true;
    default:
        return false;
    }
}

static bool act_fan(deck_fan_attr_t *a, deck_act_t act, const deck_act_arg_t *arg)
{
    uint8_t spd;

    switch (act) {
    case DECK_ACT_TOGGLE_ON:
        a->on = !a->on;
        return true;
    case DECK_ACT_SET_ON:
        if (a->on == arg->b) {
            return false;
        }
        a->on = arg->b;
        return true;
    case DECK_ACT_SET_SPEED:
        spd = clamp_u8(arg->u8, 1, 3);
        if (a->speed == spd) {
            return false;
        }
        a->speed = spd;
        return true;
    case DECK_ACT_SET_WING:
        if (a->wing == arg->u8) {
            return false;
        }
        a->wing = arg->u8;
        return true;
    default:
        return false;
    }
}

static bool act_climate(deck_climate_attr_t *a, deck_act_t act, const deck_act_arg_t *arg)
{
    int t = (act == DECK_ACT_NUDGE_TARGET) ? (a->target_c + arg->i) : arg->i;

    t = clamp_int(t, 16, 30);
    if (a->target_c == t && a->temp_c == t) {
        return false;
    }
    a->target_c = t;
    a->temp_c = t;
    return true;
}

static bool act_player(deck_player_attr_t *a, deck_act_t act, const deck_act_arg_t *arg)
{
    if (act == DECK_ACT_TOGGLE_PLAY) {
        a->playing = !a->playing;
        return true;
    }
    a->pos_s = 0;
    if (arg->i >= 0) {
        copy_str(a->track, DECK_TRACK_LEN, "Next mix");
    }
    return true;
}

static bool act_focus(deck_focus_attr_t *a, deck_act_t act, const deck_act_arg_t *arg)
{
    switch (act) {
    case DECK_ACT_SET_MINUTES:
        a->len_s = (uint16_t)arg->u8 * 60;
        a->remain_s = a->len_s;
        a->run = false;
        return true;
    case DECK_ACT_TOGGLE_RUN:
        if (a->remain_s == 0) {
            a->remain_s = a->len_s;
        }
        a->run = !a->run;
        return true;
    case DECK_ACT_PAUSE:
        if (!a->run) {
            return false;
        }
        a->run = false;
        return true;
    case DECK_ACT_RESET:
        a->remain_s = a->len_s;
        a->run = false;
        return true;
    case DECK_ACT_SKIP_S:
        if (a->remain_s > arg->u16) {
            a->remain_s = (uint16_t)(a->remain_s - arg->u16);
        } else {
            a->remain_s = 0;
            a->run = false;
        }
        return true;
    default:
        return false;
    }
}

static void dim_all_lights(uint8_t pct)
{
    uint8_t i;

    for (i = 0; i < s_count; i++) {
        if (s_objs[i].type == DECK_TYPE_LIGHT) {
            s_objs[i].attr.light.on = true;
            s_objs[i].attr.light.brightness_pct = pct;
            s_objs[i].seq++;
        }
    }
}

static bool act_settings_backlight(deck_settings_display_t *d, uint8_t raw, uint8_t *bl_out)
{
    uint8_t pct = clamp_u8(raw, 20, 100);

    if (d->backlight_pct == pct) {
        return false;
    }
    d->backlight_pct = pct;
    if (bl_out != NULL) {
        *bl_out = pct;
    }
    return true;
}

static bool act_settings_evening(deck_settings_display_t *d, uint8_t *bl_out)
{
    d->backlight_pct = 35;
    if (bl_out != NULL) {
        *bl_out = 35;
    }
    dim_all_lights(35);
    return true;
}

static bool act_settings_sleep_min(deck_settings_sleep_t *s, uint8_t min)
{
    if (s->min == min) {
        return false;
    }
    s->min = min;
    return true;
}

static bool act_settings_toggle_night(deck_settings_sleep_t *s)
{
    s->night_dim = !s->night_dim;
    return true;
}

static bool act_settings_wifi(deck_settings_wifi_t *w, const deck_act_arg_t *arg)
{
    const char *ssid = arg->s;

    if ((ssid == NULL || ssid[0] == '\0') && arg->u8 < w->ap_count) {
        ssid = w->aps[arg->u8].ssid;
    }
    if (ssid == NULL || ssid[0] == '\0') {
        return false;
    }
    if (strncmp(w->ssid, ssid, DECK_SSID_LEN) == 0 && !w->on) {
        return false;
    }
    copy_str(w->ssid, DECK_SSID_LEN, ssid);
    w->on = false;
    w->state = DECK_WIFI_STATE_DISCONNECTED;
    return true;
}

static bool act_settings_connect(deck_settings_wifi_t *w, const char *pass)
{
    if (!hw_wifi_connect(w->ssid, pass)) {
        w->state = DECK_WIFI_STATE_FAIL;
        w->on = false;
        return true;
    }
    w->state = DECK_WIFI_STATE_CONNECTING;
    w->on = false;
    return true;
}

static bool act_settings(deck_settings_attr_t *a, deck_act_t act,
                         const deck_act_arg_t *arg, uint8_t *bl_out)
{
    switch (act) {
    case DECK_ACT_SET_BACKLIGHT:
        return act_settings_backlight(&a->display, arg->u8, bl_out);
    case DECK_ACT_EVENING:
        return act_settings_evening(&a->display, bl_out);
    case DECK_ACT_SCAN_WIFI:
        return scan_wifi_aps(&a->wifi);
    case DECK_ACT_SELECT_WIFI:
        return act_settings_wifi(&a->wifi, arg);
    case DECK_ACT_CONNECT_WIFI:
        return act_settings_connect(&a->wifi, arg->s);
    case DECK_ACT_SET_SLEEP:
        return act_settings_sleep_min(&a->sleep, arg->u8);
    case DECK_ACT_TOGGLE_NIGHT_DIM:
        return act_settings_toggle_night(&a->sleep);
    default:
        return false;
    }
}

static bool apply_act(deck_obj_t *o, deck_act_t act, const deck_act_arg_t *arg, uint8_t *bl_out)
{
    const deck_act_arg_t z = {0};

    if (arg == NULL) {
        arg = &z;
    }
    if (!act_ok(o->type, act)) {
        return false;
    }
    switch (o->type) {
    case DECK_TYPE_LIGHT:
        return act_light(&o->attr.light, act, arg);
    case DECK_TYPE_FAN:
        return act_fan(&o->attr.fan, act, arg);
    case DECK_TYPE_CLIMATE:
        return act_climate(&o->attr.climate, act, arg);
    case DECK_TYPE_PLAYER:
        return act_player(&o->attr.player, act, arg);
    case DECK_TYPE_FOCUS:
        return act_focus(&o->attr.focus, act, arg);
    case DECK_TYPE_SETTINGS:
        return act_settings(&o->attr.settings, act, arg, bl_out);
    default:
        return false;
    }
}

static bool tick_settings_time(deck_settings_time_t *t, uint8_t hour, uint8_t minute, const char *greet)
{
    if (t->hour == hour && t->minute == minute) {
        return false;
    }
    t->hour = hour;
    t->minute = minute;
    copy_str(t->greeting, DECK_GREET_LEN, greet);
    return true;
}

static bool tick_settings_wifi(deck_settings_wifi_t *w)
{
    hw_wifi_state_t ws = hw_wifi_status();
    deck_wifi_state_t dws = (deck_wifi_state_t)ws;

    if (dws == w->state) {
        return false;
    }
    w->state = dws;
    w->on = (dws == DECK_WIFI_STATE_CONNECTED);
    return true;
}

static void tick_locked(time_t now, uint8_t hour, uint8_t minute, const char *greet)
{
    bool dirty = false;
    uint8_t i;
    deck_settings_attr_t *st;
    deck_focus_attr_t *f;
    deck_player_attr_t *pl;

    for (i = 0; i < s_count; i++) {
        if (s_objs[i].type == DECK_TYPE_SETTINGS) {
            st = &s_objs[i].attr.settings;
            if (tick_settings_time(&st->time, hour, minute, greet)) {
                s_objs[i].seq++;
                dirty = true;
            }
            if (tick_settings_wifi(&st->wifi)) {
                s_objs[i].seq++;
                dirty = true;
            }
        }
        if (now == s_last_tick) {
            continue;
        }
        if (s_objs[i].type == DECK_TYPE_FOCUS) {
            f = &s_objs[i].attr.focus;
            if (f->run && f->remain_s > 0) {
                f->remain_s--;
                if (f->remain_s == 0) {
                    f->run = false;
                }
                s_objs[i].seq++;
                dirty = true;
            }
        }
        if (s_objs[i].type == DECK_TYPE_PLAYER) {
            pl = &s_objs[i].attr.player;
            if (pl->playing && pl->pos_s < pl->len_s) {
                pl->pos_s++;
                s_objs[i].seq++;
                dirty = true;
            }
        }
    }
    if (now != s_last_tick) {
        s_last_tick = now;
    }
    if (dirty) {
        bump();
    }
}

#ifdef UI_SIM
static VOID CALLBACK on_time_tick(PVOID param, BOOLEAN fired)
{
    time_t now;
    uint8_t hour;
    uint8_t minute;
    char greet[DECK_GREET_LEN];

    (void)param;
    (void)fired;
    if (!hw_clock_get(&now)) {
        now = time(NULL);
    }
    fill_clock(&hour, &minute, greet, now);
    db_lock();
    tick_locked(now, hour, minute, greet);
    db_unlock();
}
#else
static void on_time_tick(void *arg)
{
    time_t now;
    uint8_t hour;
    uint8_t minute;
    char greet[DECK_GREET_LEN];

    (void)arg;
    if (!hw_clock_get(&now)) {
        now = time(NULL);
    }
    fill_clock(&hour, &minute, greet, now);
    db_lock();
    tick_locked(now, hour, minute, greet);
    db_unlock();
}
#endif

static void start_time_tick(void)
{
#ifdef UI_SIM
    (void)CreateTimerQueueTimer(&s_timer, NULL, on_time_tick, NULL,
            DECK_TICK_MS, DECK_TICK_MS, WT_EXECUTEDEFAULT);
#else
    const esp_timer_create_args_t args = {
        .callback = &on_time_tick,
        .name = "deck",
    };

    if (esp_timer_create(&args, &s_timer) == ESP_OK) {
        (void)esp_timer_start_periodic(s_timer, DECK_TICK_MS * 1000);
    }
#endif
}

void deck_init(void)
{
    time_t now;

#ifdef UI_SIM
    InitializeCriticalSection(&s_lock);
#else
    s_lock = xSemaphoreCreateRecursiveMutex();
#endif

    if (!hw_clock_get(&now)) {
        now = time(NULL);
    }

    db_lock();
    memset(s_objs, 0, sizeof(s_objs));
    s_count = 0;
    s_next_id = 0;
    s_last_tick = now;
    s_seq = 1;
    db_unlock();

    (void)deck_create(DECK_TYPE_SETTINGS, "Settings");
    start_time_tick();
}

deck_id_t deck_find(deck_type_t type)
{
    uint8_t i;
    deck_id_t id = DECK_ID_NONE;

    db_lock();
    for (i = 0; i < s_count; i++) {
        if (s_objs[i].type == type) {
            id = s_objs[i].id;
            break;
        }
    }
    db_unlock();
    return id;
}

deck_id_t deck_create(deck_type_t type, const char *name)
{
    deck_obj_t *ex;
    deck_obj_t *o;
    const char *n = "";
    uint8_t bl = 80;
    hw_climate_t climate;

    memset(&climate, 0, sizeof(climate));

    if (!type_known(type)) {
        return DECK_ID_NONE;
    }
    if (name != NULL && name[0] != '\0') {
        n = name;
    }
    if (type == DECK_TYPE_SETTINGS) {
        bl = hw_backlight_get();
        if (bl < 20) {
            bl = 80;
        }
    }
    if (type == DECK_TYPE_CLIMATE || type == DECK_TYPE_WEATHER) {
        (void)hw_climate_read(&climate);
    }

    db_lock();
    ex = find_named(type, n);
    if (ex != NULL) {
        deck_id_t id = ex->id;
        db_unlock();
        return id;
    }
    if (s_count >= DECK_OBJ_MAX || s_next_id == 255) {
        db_unlock();
        return DECK_ID_NONE;
    }
    o = &s_objs[s_count];
    memset(o, 0, sizeof(*o));
    o->id = (deck_id_t)(s_next_id + 1);
    s_next_id = o->id;
    o->type = type;
    o->seq = 1;
    copy_str(o->name, DECK_NAME_LEN, n);
    fill_defaults(o);
    if (type == DECK_TYPE_SETTINGS) {
        o->attr.settings.display.backlight_pct = bl;
    }
    if ((type == DECK_TYPE_CLIMATE || type == DECK_TYPE_WEATHER) && climate.available) {
        int tc = (int)(climate.temperature_c + 0.5f);
        if (type == DECK_TYPE_CLIMATE) {
            o->attr.climate.temp_c = tc;
            o->attr.climate.target_c = tc;
        } else {
            o->attr.weather.temp_c = tc;
        }
    }
    s_count++;
    bump();
    {
        deck_id_t id = o->id;
        db_unlock();
        return id;
    }
}

uint32_t deck_seq(void)
{
    uint32_t seq;

    db_lock();
    seq = s_seq;
    db_unlock();
    return seq;
}

bool deck_get_obj(deck_id_t id, deck_obj_t *out)
{
    deck_obj_t *o;
    bool ok = false;

    if (out == NULL) {
        return false;
    }
    db_lock();
    o = find_id(id);
    if (o != NULL) {
        *out = *o;
        ok = true;
    }
    db_unlock();
    return ok;
}

bool deck_action(deck_id_t id, deck_act_t act, const deck_act_arg_t *arg)
{
    deck_obj_t *o;
    bool dirty = false;
    uint8_t bl = 0;
    bool set_bl = false;

    if (act == DECK_ACT_NONE) {
        return false;
    }
    db_lock();
    o = find_id(id);
    if (o != NULL) {
        dirty = apply_act(o, act, arg, &bl);
        if (dirty) {
            o->seq++;
            bump();
            if (o->type == DECK_TYPE_SETTINGS &&
                    (act == DECK_ACT_SET_BACKLIGHT || act == DECK_ACT_EVENING)) {
                set_bl = true;
                if (bl == 0) {
                    bl = 80;
                }
            }
        }
    }
    db_unlock();
    if (set_bl) {
        hw_backlight_set(bl);
    }
    return dirty;
}
