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

static deck_snapshot_t s_snap;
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
    s_snap.seq++;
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
        return act == DECK_ACT_SET_BACKLIGHT || act == DECK_ACT_EVENING;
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
    for (i = 0; i < s_snap.count; i++) {
        if (s_snap.obj[i].id == id) {
            return &s_snap.obj[i];
        }
    }
    return NULL;
}

static deck_obj_t *find_named(deck_type_t type, const char *name)
{
    uint8_t i;

    for (i = 0; i < s_snap.count; i++) {
        if (s_snap.obj[i].type == type &&
                strncmp(s_snap.obj[i].name, name, DECK_NAME_LEN) == 0) {
            return &s_snap.obj[i];
        }
    }
    return NULL;
}

static void fill_defaults(deck_obj_t *o)
{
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
        o->attr.settings.backlight_pct = 80;
        break;
    default:
        break;
    }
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

static bool apply_act(deck_obj_t *o, deck_act_t act, const deck_act_arg_t *arg, uint8_t *bl_out)
{
    const deck_act_arg_t z = {0};
    int t;
    uint8_t pct;
    uint16_t sec;
    uint8_t i;

    if (arg == NULL) {
        arg = &z;
    }
    if (!act_ok(o->type, act)) {
        return false;
    }
    switch (o->type) {
    case DECK_TYPE_LIGHT:
        if (act == DECK_ACT_TOGGLE_ON) {
            o->attr.light.on = !o->attr.light.on;
            return true;
        }
        if (act == DECK_ACT_SET_ON && o->attr.light.on != arg->b) {
            o->attr.light.on = arg->b;
            return true;
        }
        if (act == DECK_ACT_SET_BRIGHTNESS) {
            pct = arg->u8;
            if (pct < 20) {
                pct = 20;
            }
            if (pct > 100) {
                pct = 100;
            }
            if (o->attr.light.brightness_pct != pct) {
                o->attr.light.brightness_pct = pct;
                return true;
            }
        }
        return false;
    case DECK_TYPE_FAN:
        if (act == DECK_ACT_TOGGLE_ON) {
            o->attr.fan.on = !o->attr.fan.on;
            return true;
        }
        if (act == DECK_ACT_SET_ON && o->attr.fan.on != arg->b) {
            o->attr.fan.on = arg->b;
            return true;
        }
        if (act == DECK_ACT_SET_SPEED) {
            pct = arg->u8;
            if (pct < 1) {
                pct = 1;
            }
            if (pct > 3) {
                pct = 3;
            }
            if (o->attr.fan.speed != pct) {
                o->attr.fan.speed = pct;
                return true;
            }
        }
        if (act == DECK_ACT_SET_WING && o->attr.fan.wing != arg->u8) {
            o->attr.fan.wing = arg->u8;
            return true;
        }
        return false;
    case DECK_TYPE_CLIMATE:
        t = o->attr.climate.target_c;
        if (act == DECK_ACT_NUDGE_TARGET) {
            t += arg->i;
        } else {
            t = arg->i;
        }
        if (t < 16) {
            t = 16;
        }
        if (t > 30) {
            t = 30;
        }
        if (o->attr.climate.target_c != t || o->attr.climate.temp_c != t) {
            o->attr.climate.target_c = t;
            o->attr.climate.temp_c = t;
            return true;
        }
        return false;
    case DECK_TYPE_PLAYER:
        if (act == DECK_ACT_TOGGLE_PLAY) {
            o->attr.player.playing = !o->attr.player.playing;
            return true;
        }
        o->attr.player.pos_s = 0;
        if (arg->i >= 0) {
            copy_str(o->attr.player.track, DECK_TRACK_LEN, "Next mix");
        }
        return true;
    case DECK_TYPE_FOCUS:
        if (act == DECK_ACT_SET_MINUTES) {
            o->attr.focus.len_s = (uint16_t)arg->u8 * 60;
            o->attr.focus.remain_s = o->attr.focus.len_s;
            o->attr.focus.run = false;
            return true;
        }
        if (act == DECK_ACT_TOGGLE_RUN) {
            if (o->attr.focus.remain_s == 0) {
                o->attr.focus.remain_s = o->attr.focus.len_s;
            }
            o->attr.focus.run = !o->attr.focus.run;
            return true;
        }
        if (act == DECK_ACT_PAUSE) {
            if (o->attr.focus.run) {
                o->attr.focus.run = false;
                return true;
            }
            return false;
        }
        if (act == DECK_ACT_RESET) {
            o->attr.focus.remain_s = o->attr.focus.len_s;
            o->attr.focus.run = false;
            return true;
        }
        sec = arg->u16;
        if (o->attr.focus.remain_s > sec) {
            o->attr.focus.remain_s = (uint16_t)(o->attr.focus.remain_s - sec);
        } else {
            o->attr.focus.remain_s = 0;
            o->attr.focus.run = false;
        }
        return true;
    case DECK_TYPE_SETTINGS:
        if (act == DECK_ACT_SET_BACKLIGHT) {
            pct = arg->u8;
            if (pct < 20) {
                pct = 20;
            }
            if (pct > 100) {
                pct = 100;
            }
            if (o->attr.settings.backlight_pct != pct) {
                o->attr.settings.backlight_pct = pct;
                if (bl_out != NULL) {
                    *bl_out = pct;
                }
                return true;
            }
            return false;
        }
        if (act == DECK_ACT_EVENING) {
            o->attr.settings.backlight_pct = 35;
            if (bl_out != NULL) {
                *bl_out = 35;
            }
            for (i = 0; i < s_snap.count; i++) {
                if (s_snap.obj[i].type == DECK_TYPE_LIGHT) {
                    s_snap.obj[i].attr.light.on = true;
                    s_snap.obj[i].attr.light.brightness_pct = 35;
                }
            }
            return true;
        }
        return false;
    default:
        return false;
    }
}

static void tick_locked(time_t now, uint8_t hour, uint8_t minute, const char *greet)
{
    bool dirty = false;
    uint8_t i;
    deck_focus_attr_t *f;
    deck_player_attr_t *pl;

    if (s_snap.hour != hour || s_snap.minute != minute) {
        s_snap.hour = hour;
        s_snap.minute = minute;
        copy_str(s_snap.greeting, DECK_GREET_LEN, greet);
        dirty = true;
    }
    for (i = 0; i < s_snap.count; i++) {
        if (now == s_last_tick) {
            continue;
        }
        if (s_snap.obj[i].type == DECK_TYPE_FOCUS) {
            f = &s_snap.obj[i].attr.focus;
            if (f->run && f->remain_s > 0) {
                f->remain_s--;
                if (f->remain_s == 0) {
                    f->run = false;
                }
                dirty = true;
            }
        }
        if (s_snap.obj[i].type == DECK_TYPE_PLAYER) {
            pl = &s_snap.obj[i].attr.player;
            if (pl->playing && pl->pos_s < pl->len_s) {
                pl->pos_s++;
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
    uint8_t hour;
    uint8_t minute;
    char greet[DECK_GREET_LEN];

#ifdef UI_SIM
    InitializeCriticalSection(&s_lock);
#else
    s_lock = xSemaphoreCreateRecursiveMutex();
#endif

    if (!hw_clock_get(&now)) {
        now = time(NULL);
    }
    fill_clock(&hour, &minute, greet, now);

    db_lock();
    memset(&s_snap, 0, sizeof(s_snap));
    s_next_id = 0;
    s_last_tick = now;
    s_snap.hour = hour;
    s_snap.minute = minute;
    copy_str(s_snap.greeting, DECK_GREET_LEN, greet);
    s_snap.wifi_on = true;
    copy_str(s_snap.wifi_ssid, DECK_SSID_LEN, "Desk Network");
    s_snap.battery_pct = 75;
    s_snap.seq = 1;
    db_unlock();

    start_time_tick();
}

deck_id_t deck_find(deck_type_t type)
{
    uint8_t i;
    deck_id_t id = DECK_ID_NONE;

    db_lock();
    for (i = 0; i < s_snap.count; i++) {
        if (s_snap.obj[i].type == type) {
            id = s_snap.obj[i].id;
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
    if (s_snap.count >= DECK_OBJ_MAX || s_next_id == 255) {
        db_unlock();
        return DECK_ID_NONE;
    }
    o = &s_snap.obj[s_snap.count];
    memset(o, 0, sizeof(*o));
    o->id = (deck_id_t)(s_next_id + 1);
    s_next_id = o->id;
    o->type = type;
    copy_str(o->name, DECK_NAME_LEN, n);
    fill_defaults(o);
    if (type == DECK_TYPE_SETTINGS) {
        o->attr.settings.backlight_pct = bl;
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
    s_snap.count++;
    bump();
    {
        deck_id_t id = o->id;
        db_unlock();
        return id;
    }
}

void deck_get(deck_snapshot_t *out)
{
    if (out == NULL) {
        return;
    }
    db_lock();
    *out = s_snap;
    db_unlock();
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
