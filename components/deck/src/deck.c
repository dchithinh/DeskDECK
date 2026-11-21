#include "deck/deck.h"
#include "deck/deck_hub.h"
#include "deck_sync.h"
#include "deck_focus.h"
#include "esp_log.h"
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

static deck_obj_t   s_objs[DECK_OBJ_MAX];
static uint8_t      s_count;
static uint32_t     s_seq;
static deck_id_t    s_next_id;
static uint64_t     s_last_monotonic_ms;
static uint32_t     s_tick_carry_ms;
static bool         s_wifi_boot_pending;

#ifdef UI_SIM
static CRITICAL_SECTION s_lock;
static HANDLE s_timer;
static volatile LONG s_test_clock;
#else
static SemaphoreHandle_t s_lock;
static esp_timer_handle_t s_timer;
#endif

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
    case DECK_TYPE_CAMERA:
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
               act == DECK_ACT_PAUSE || act == DECK_ACT_RESET || act == DECK_ACT_SKIP_S ||
               act == DECK_ACT_FOCUS_SET_DURATION || act == DECK_ACT_FOCUS_SET_DAILY_GOAL ||
               act == DECK_ACT_FOCUS_SET_AUTO_BREAK;
    case DECK_TYPE_SETTINGS:
        return act == DECK_ACT_SET_BACKLIGHT || act == DECK_ACT_EVENING ||
               act == DECK_ACT_SCAN_WIFI || act == DECK_ACT_SELECT_WIFI ||
               act == DECK_ACT_CONNECT_WIFI || act == DECK_ACT_FORGET_WIFI ||
               act == DECK_ACT_SET_SLEEP ||
               act == DECK_ACT_SET_IDLE ||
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

    if (now < DECK_TIME_MIN_VALID) {
        *hour = 24;
        *minute = 0;
        greet[0] = '\0';
        return;
    }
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
                w->aps[i].rssi != aps[i].rssi ||
                w->aps[i].open != aps[i].open) {
            changed = true;
        }
        copy_str(w->aps[i].ssid, DECK_SSID_LEN, aps[i].ssid);
        w->aps[i].rssi = aps[i].rssi;
        w->aps[i].open = aps[i].open;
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
        deck_focus_defaults(&o->attr.focus);
        break;
    case DECK_TYPE_WEATHER:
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
        o->attr.settings.idle.min = 0;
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
    return deck_focus_apply(a, act, arg);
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

static bool act_settings_idle_min(deck_settings_idle_t *s, uint8_t min)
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

static int wifi_saved_index(const deck_settings_wifi_t *w, const char *ssid)
{
    uint8_t i;

    if (ssid == NULL || ssid[0] == '\0') {
        return -1;
    }
    for (i = 0; i < w->saved_count && i < DECK_WIFI_SAVED_MAX; i++) {
        if (strncmp(w->saved[i].ssid, ssid, DECK_SSID_LEN) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static void wifi_remember_success(deck_settings_wifi_t *w)
{
    int idx;

    if (w->ssid[0] == '\0') {
        return;
    }
    idx = wifi_saved_index(w, w->ssid);
    if (idx >= 0) {
        if (w->pending_pass[0] != '\0') {
            copy_str(w->saved[idx].pass, DECK_WIFI_PASS_LEN, w->pending_pass);
        }
        copy_str(w->last_ssid, DECK_SSID_LEN, w->ssid);
        return;
    }
    if (w->saved_count >= DECK_WIFI_SAVED_MAX) {
        memmove(&w->saved[0], &w->saved[1],
                sizeof(w->saved[0]) * (DECK_WIFI_SAVED_MAX - 1));
        w->saved_count = DECK_WIFI_SAVED_MAX - 1;
        memset(&w->saved[w->saved_count], 0, sizeof(w->saved[0]));
    }
    copy_str(w->saved[w->saved_count].ssid, DECK_SSID_LEN, w->ssid);
    copy_str(w->saved[w->saved_count].pass, DECK_WIFI_PASS_LEN, w->pending_pass);
    w->saved_count++;
    copy_str(w->last_ssid, DECK_SSID_LEN, w->ssid);
}

static bool act_settings_connect(deck_settings_wifi_t *w, const char *pass)
{
    const char *use_pass = (pass != NULL) ? pass : "";
    int idx;

    copy_str(w->pending_pass, DECK_WIFI_PASS_LEN, use_pass);
    if (use_pass[0] == '\0') {
        idx = wifi_saved_index(w, w->ssid);
        if (idx >= 0) {
            use_pass = w->saved[idx].pass;
            copy_str(w->pending_pass, DECK_WIFI_PASS_LEN, use_pass);
        }
    }
    if (!hw_wifi_connect(w->ssid, use_pass)) {
        w->state = DECK_WIFI_STATE_FAIL;
        w->on = false;
        return true;
    }
    w->state = DECK_WIFI_STATE_CONNECTING;
    w->on = false;
    return true;
}

static bool act_settings_forget(deck_settings_wifi_t *w, const char *ssid)
{
    int idx;
    uint8_t i;
    bool current;

    if ((ssid == NULL || ssid[0] == '\0') && w->ssid[0] != '\0') {
        ssid = w->ssid;
    }
    if (ssid == NULL || ssid[0] == '\0') {
        return false;
    }
    current = (strncmp(w->ssid, ssid, DECK_SSID_LEN) == 0);
    idx = wifi_saved_index(w, ssid);
    if (idx >= 0) {
        for (i = (uint8_t)idx; i + 1 < w->saved_count; i++) {
            w->saved[i] = w->saved[i + 1];
        }
        w->saved_count--;
        memset(&w->saved[w->saved_count], 0, sizeof(w->saved[0]));
        if (strncmp(w->last_ssid, ssid, DECK_SSID_LEN) == 0) {
            w->last_ssid[0] = '\0';
        }
    } else if (!current) {
        return false;
    }
    if (current) {
        hw_wifi_disconnect();
        w->on = false;
        w->state = DECK_WIFI_STATE_DISCONNECTED;
    }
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
    case DECK_ACT_FORGET_WIFI:
        return act_settings_forget(&a->wifi, arg->s);
    case DECK_ACT_SET_SLEEP:
        return act_settings_sleep_min(&a->sleep, arg->u8);
    case DECK_ACT_SET_IDLE:
        return act_settings_idle_min(&a->idle, arg->u8);
    case DECK_ACT_TOGGLE_NIGHT_DIM:
        return act_settings_toggle_night(&a->sleep);
    default:
        return false;
    }
}

static bool apply_act(deck_obj_t *o, deck_act_t act, const deck_act_arg_t *arg, uint8_t *bl_out)
{
    const deck_act_arg_t z = {0};
    const deck_act_arg_t *focus_arg = arg;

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
        return act_focus(&o->attr.focus, act, focus_arg);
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

static uint8_t tick_locked(time_t now, uint8_t hour, uint8_t minute,
                           const char *greet, uint32_t elapsed_s, bool *persist)
{
    bool dirty = false;
    uint8_t completed_mask = 0;
    uint8_t i;
    uint32_t second;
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
                if (st->wifi.state == DECK_WIFI_STATE_CONNECTED) {
                    wifi_remember_success(&st->wifi);
                    *persist = true;
                }
            }
        }
        if (s_objs[i].type == DECK_TYPE_FOCUS) {
            f = &s_objs[i].attr.focus;
            if (deck_focus_prune(f, now, now >= DECK_TIME_MIN_VALID)) {
                *persist = true;
                s_objs[i].seq++;
                dirty = true;
                ESP_LOGW("DECK", "Focus week rolled to %lu",
                         (unsigned long)f->history.week_key);
            }
            if (elapsed_s > 0 && f->timer.run && f->timer.remain_s > 0) {
                for (second = 0; second < elapsed_s && f->timer.run; second++) {
                    deck_focus_complete_t completed = deck_focus_tick(f, now, now >= DECK_TIME_MIN_VALID);
                    if (completed != DECK_FOCUS_COMPLETE_NONE) {
                        completed_mask |= (uint8_t)(1u << (completed - DECK_FOCUS_COMPLETE_WORK));
                        if (completed == DECK_FOCUS_COMPLETE_WORK) {
                            uint8_t d;

                            *persist = true;
                            for (d = 0; d < DECK_FOCUS_WEEK_DAYS; d++) {
                                if (f->history.days[d].date_key == deck_focus_date_key(now)) {
                                    break;
                                }
                            }
                            ESP_LOGI("DECK",
                                     "Focus work recorded week=%lu date=%lu slot=%u min=%u sessions=%u",
                                     (unsigned long)f->history.week_key,
                                     (unsigned long)deck_focus_date_key(now),
                                     (unsigned)d,
                                     (unsigned)(d < DECK_FOCUS_WEEK_DAYS ? f->history.days[d].minutes : 0),
                                     (unsigned)(d < DECK_FOCUS_WEEK_DAYS ? f->history.days[d].sessions : 0));
                        }
                    }
                }
                s_objs[i].seq++;
                dirty = true;
            }
        }
        if (s_objs[i].type == DECK_TYPE_PLAYER) {
            pl = &s_objs[i].attr.player;
            if (elapsed_s > 0 && pl->playing && pl->pos_s < pl->len_s) {
                uint32_t remaining = (uint32_t)pl->len_s - pl->pos_s;
                pl->pos_s += (uint16_t)(elapsed_s < remaining ? elapsed_s : remaining);
                s_objs[i].seq++;
                dirty = true;
            }
        }
    }
    if (dirty) {
        bump();
    }
    return completed_mask;
}

static uint64_t monotonic_ms(void)
{
#ifdef UI_SIM
    return GetTickCount64();
#else
    return (uint64_t)esp_timer_get_time() / 1000u;
#endif
}

static void time_tick_at(time_t now, uint64_t monotonic_now_ms)
{
    uint8_t hour;
    uint8_t minute;
    char greet[DECK_GREET_LEN];
    bool persist = false;
    uint8_t completed_mask;
    uint32_t elapsed_s;
    uint64_t elapsed_ms;
    uint8_t sound;

    fill_clock(&hour, &minute, greet, now);
    db_lock();
    elapsed_ms = monotonic_now_ms >= s_last_monotonic_ms
                     ? monotonic_now_ms - s_last_monotonic_ms : 0;
    s_last_monotonic_ms = monotonic_now_ms;
    elapsed_ms += s_tick_carry_ms;
    elapsed_s = (uint32_t)(elapsed_ms / 1000u);
    s_tick_carry_ms = (uint32_t)(elapsed_ms % 1000u);
    if (elapsed_s > 3600u) elapsed_s = 3600u;
    completed_mask = tick_locked(now, hour, minute, greet, elapsed_s, &persist);
    db_unlock();
    if (persist) {
        deck_sync_notify();
    }
    if (s_wifi_boot_pending) {
        deck_wifi_boot_reconnect();
    }
    for (sound = 0; sound < 3; sound++) {
        if ((completed_mask & (1u << sound)) != 0) {
            hw_focus_completion_sound((hw_sound_t)sound);
        }
    }
}

#ifdef UI_SIM
static VOID CALLBACK on_time_tick(PVOID param, BOOLEAN fired)
{
    time_t now;

    (void)param;
    (void)fired;
    if (InterlockedCompareExchange(&s_test_clock, 0, 0) != 0) return;
    if (!hw_clock_get(&now)) {
        now = time(NULL);
    }
    time_tick_at(now, monotonic_ms());
}

void deck_test_time_begin(uint64_t monotonic_start_ms)
{
    InterlockedExchange(&s_test_clock, 1);
    db_lock();
    s_last_monotonic_ms = monotonic_start_ms;
    s_tick_carry_ms = 0;
    db_unlock();
}

void deck_test_time_tick(time_t wall_s, uint64_t monotonic_now_ms)
{
    time_tick_at(wall_s, monotonic_now_ms);
}
#else
static void on_time_tick(void *arg)
{
    time_t now;

    (void)arg;
    if (!hw_clock_get(&now)) {
        now = time(NULL);
    }
    time_tick_at(now, monotonic_ms());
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

static void init_settings_from_storage(deck_id_t sid)
{
    deck_settings_attr_t loaded;
    deck_obj_t *sobj;
    bool ok;

    if (sid == DECK_ID_NONE) {
        return;
    }

    /* Load from storage OUTSIDE the lock — ESP_LOG* calls inside may block
     * on the UART mutex and must not be preempted while holding db_lock. */
    db_lock();
    sobj = find_id(sid);
    if (sobj != NULL) {
        loaded = sobj->attr.settings;
    } else {
        db_unlock();
        return;
    }
    db_unlock();

    /* Perform the storage read (may log) with no lock held */
    ok = deck_sync_load_initial(&loaded);

    /* Re-acquire lock only to write the result back */
    if (ok) {
        db_lock();
        sobj = find_id(sid);
        if (sobj != NULL) {
            sobj->attr.settings = loaded;
        }
        db_unlock();
        hw_backlight_set(loaded.display.backlight_pct);
    }
    deck_wifi_boot_reconnect();
}

void deck_init(void)
{
    time_t now;
    deck_id_t sid;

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
    s_last_monotonic_ms = monotonic_ms();
    s_tick_carry_ms = 0;
#ifdef UI_SIM
    InterlockedExchange(&s_test_clock, 0);
#endif
    s_seq = 1;
    db_unlock();

    (void)hw_storage_init();
    sid = deck_create(DECK_TYPE_SETTINGS, "Settings");
    init_settings_from_storage(sid);
    (void)deck_sync_init();
    (void)hub_init();
    start_time_tick();
}

const char *deck_type_to_str(deck_type_t type)
{
    switch (type) {
    case DECK_TYPE_LIGHT:    return "light";
    case DECK_TYPE_FAN:      return "fan";
    case DECK_TYPE_CLIMATE:  return "climate";
    case DECK_TYPE_PLAYER:   return "player";
    case DECK_TYPE_FOCUS:    return "focus";
    case DECK_TYPE_WEATHER:  return "weather";
    case DECK_TYPE_SETTINGS: return "settings";
    case DECK_TYPE_CAMERA:   return "camera";
    default:                 return "none";
    }
}

deck_type_t deck_type_from_str(const char *str)
{
    if (str == NULL) {
        return DECK_TYPE_NONE;
    }
    if (strcmp(str, "light") == 0)    return DECK_TYPE_LIGHT;
    if (strcmp(str, "fan") == 0)      return DECK_TYPE_FAN;
    if (strcmp(str, "climate") == 0)  return DECK_TYPE_CLIMATE;
    if (strcmp(str, "player") == 0)   return DECK_TYPE_PLAYER;
    if (strcmp(str, "focus") == 0)    return DECK_TYPE_FOCUS;
    if (strcmp(str, "weather") == 0)  return DECK_TYPE_WEATHER;
    if (strcmp(str, "settings") == 0) return DECK_TYPE_SETTINGS;
    if (strcmp(str, "camera") == 0)   return DECK_TYPE_CAMERA;
    return DECK_TYPE_NONE;
}

static bool ssid_in_hw_aps(const hw_wifi_ap_t *aps, uint8_t n, const char *ssid)
{
    uint8_t i;

    if (ssid == NULL || ssid[0] == '\0') {
        return false;
    }
    for (i = 0; i < n; i++) {
        if (strncmp(aps[i].ssid, ssid, DECK_SSID_LEN) == 0) {
            return true;
        }
    }
    return false;
}

void deck_wifi_boot_reconnect(void)
{
    deck_id_t id;
    deck_obj_t obj;
    hw_wifi_ap_t aps[DECK_WIFI_AP_MAX];
    uint8_t n;
    uint8_t i;
    char ssid[DECK_SSID_LEN];
    deck_act_arg_t arg = {0};

    id = deck_find(DECK_TYPE_SETTINGS);
    if (id == DECK_ID_NONE || !deck_get_obj(id, &obj)) {
        return;
    }
    n = hw_wifi_scan(aps, DECK_WIFI_AP_MAX);
    if (n == 0) {
        s_wifi_boot_pending = true;
        return;
    }
    s_wifi_boot_pending = false;
    ssid[0] = '\0';
    if (obj.attr.settings.wifi.last_ssid[0] != '\0' &&
            wifi_saved_index(&obj.attr.settings.wifi, obj.attr.settings.wifi.last_ssid) >= 0 &&
            ssid_in_hw_aps(aps, n, obj.attr.settings.wifi.last_ssid)) {
        copy_str(ssid, DECK_SSID_LEN, obj.attr.settings.wifi.last_ssid);
    }
    if (ssid[0] == '\0') {
        for (i = 0; i < obj.attr.settings.wifi.saved_count && i < DECK_WIFI_SAVED_MAX; i++) {
            if (ssid_in_hw_aps(aps, n, obj.attr.settings.wifi.saved[i].ssid)) {
                copy_str(ssid, DECK_SSID_LEN, obj.attr.settings.wifi.saved[i].ssid);
                break;
            }
        }
    }
    if (ssid[0] == '\0') {
        return;
    }
    arg.s = ssid;
    (void)deck_action(id, DECK_ACT_SELECT_WIFI, &arg);
    arg.s = "";
    (void)deck_action(id, DECK_ACT_CONNECT_WIFI, &arg);
}

bool deck_wifi_login_known(const char *ssid)
{
    deck_obj_t obj;
    deck_id_t id;
    uint8_t i;

    if (ssid == NULL || ssid[0] == '\0') {
        return false;
    }
    id = deck_find(DECK_TYPE_SETTINGS);
    if (id == DECK_ID_NONE || !deck_get_obj(id, &obj)) {
        return false;
    }
    for (i = 0; i < obj.attr.settings.wifi.saved_count && i < DECK_WIFI_SAVED_MAX; i++) {
        if (strncmp(obj.attr.settings.wifi.saved[i].ssid, ssid, DECK_SSID_LEN) == 0) {
            return true;
        }
    }
    return false;
}

bool deck_camera_config_validate(const deck_camera_config_t *cfg)
{
    size_t i;
    if (cfg == NULL || cfg->host[0] == '\0' || cfg->path[0] != '/' || cfg->port == 0 ||
        !memchr(cfg->host, 0, sizeof(cfg->host)) ||
        !memchr(cfg->path, 0, sizeof(cfg->path)) ||
        !memchr(cfg->username, 0, sizeof(cfg->username)) ||
        !memchr(cfg->password, 0, sizeof(cfg->password))) {
        return false;
    }
    for (i = 0; cfg->host[i]; i++) {
        char c = cfg->host[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '-')) return false;
    }
    for (i = 0; cfg->path[i]; i++) {
        unsigned char c = (unsigned char)cfg->path[i];
        if (c <= 32 || c >= 127 || c == '"' || c == '\\') return false;
    }
    for (i = 0; cfg->username[i]; i++) {
        unsigned char c = (unsigned char)cfg->username[i];
        if (c < 33 || c >= 127 || c == '"' || c == '\\') return false;
    }
    for (i = 0; cfg->password[i]; i++) {
        unsigned char c = (unsigned char)cfg->password[i];
        if (c < 33 || c >= 127 || c == '"' || c == '\\') return false;
    }
    return true;
}

bool deck_camera_set_config(deck_id_t id, const deck_camera_config_t *cfg)
{
    deck_obj_t *object;

    if (!deck_camera_config_validate(cfg)) {
        return false;
    }
    db_lock();
    object = find_id(id);
    if (object == NULL || object->type != DECK_TYPE_CAMERA) {
        db_unlock();
        return false;
    }
    object->attr.camera.config = *cfg;
    object->seq++;
    bump();
    db_unlock();
    deck_sync_notify();
    return true;
}

bool deck_weather_set_place(deck_id_t id, const char *place, float lat, float lon)
{
    deck_obj_t *object;
    size_t len;

    if (place == NULL || !(len = strlen(place)) || len >= DECK_WEATHER_PLACE_LEN ||
        strchr(place, '"') != NULL || strchr(place, '\\') != NULL) {
        return false;
    }
    if (lat < -90.0f || lat > 90.0f || lon < -180.0f || lon > 180.0f) {
        return false;
    }
    db_lock();
    object = find_id(id);
    if (object == NULL || object->type != DECK_TYPE_WEATHER) {
        db_unlock();
        return false;
    }
    copy_str(object->attr.weather.place, sizeof(object->attr.weather.place), place);
    object->attr.weather.lat = lat;
    object->attr.weather.lon = lon;
    object->attr.weather.live = false;
    object->seq++;
    bump();
    db_unlock();
    deck_sync_notify();
    return true;
}

bool deck_weather_apply_snapshot(deck_id_t id, const deck_weather_attr_t *snap)
{
    deck_obj_t *object;
    char place[DECK_WEATHER_PLACE_LEN];
    float lat;
    float lon;

    if (snap == NULL) {
        return false;
    }
    db_lock();
    object = find_id(id);
    if (object == NULL || object->type != DECK_TYPE_WEATHER) {
        db_unlock();
        return false;
    }
    copy_str(place, sizeof(place), object->attr.weather.place);
    lat = object->attr.weather.lat;
    lon = object->attr.weather.lon;
    object->attr.weather = *snap;
    copy_str(object->attr.weather.place, sizeof(object->attr.weather.place), place);
    object->attr.weather.lat = lat;
    object->attr.weather.lon = lon;
    object->attr.weather.live = true;
    object->seq++;
    bump();
    db_unlock();
    return true;
}

void deck_weather_invalidate(deck_id_t id)
{
    deck_obj_t *object;

    db_lock();
    object = find_id(id);
    if (object != NULL && object->type == DECK_TYPE_WEATHER && object->attr.weather.live) {
        object->attr.weather.live = false;
        object->seq++;
        bump();
    }
    db_unlock();
}

bool deck_camera_set_name(deck_id_t id, const char *name)
{
    deck_obj_t *object;
    size_t len;
    if (!name || !(len = strlen(name)) || len >= DECK_NAME_LEN ||
        strchr(name, '"') || strchr(name, '\\')) return false;
    db_lock();
    object = find_id(id);
    if (!object || object->type != DECK_TYPE_CAMERA ||
        (find_named(DECK_TYPE_CAMERA, name) && strcmp(object->name, name))) {
        db_unlock();
        return false;
    }
    copy_str(object->name, sizeof(object->name), name);
    object->seq++;
    bump();
    db_unlock();
    deck_sync_notify();
    return true;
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

deck_id_t deck_find_by_name(deck_type_t type, const char *name)
{
    deck_obj_t *o;
    deck_id_t id = DECK_ID_NONE;

    if (name == NULL) {
        return DECK_ID_NONE;
    }
    db_lock();
    o = find_named(type, name);
    if (o != NULL) {
        id = o->id;
    }
    db_unlock();
    return id;
}

deck_id_t deck_create_ext(deck_type_t type, const char *name, const char *room, bool pinned)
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
    if (type == DECK_TYPE_CLIMATE) {
        (void)hw_climate_read(&climate);
    }

    db_lock();
    ex = find_named(type, n);
    if (ex != NULL) {
        if (pinned && !ex->pinned) {
            ex->pinned = true;
            bump();
            deck_sync_notify();
        }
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
    o->pinned = pinned;
    copy_str(o->name, DECK_NAME_LEN, n);
    if (room != NULL) {
        copy_str(o->room, DECK_NAME_LEN, room);
    }
    fill_defaults(o);
    if (type == DECK_TYPE_SETTINGS) {
        o->attr.settings.display.backlight_pct = bl;
    }
    if (type == DECK_TYPE_CLIMATE && climate.available) {
        int tc = (int)(climate.temperature_c + 0.5f);
        o->attr.climate.temp_c = tc;
        o->attr.climate.target_c = tc;
    }
    s_count++;
    bump();
    {
        deck_id_t id = o->id;
        db_unlock();
        return id;
    }
}

deck_id_t deck_create(deck_type_t type, const char *name)
{
    return deck_create_ext(type, name, "", false);
}

uint8_t deck_get_all(deck_obj_t *out_arr, uint8_t max_count)
{
    uint8_t i, copied = 0;

    if (out_arr == NULL || max_count == 0) {
        return 0;
    }
    db_lock();
    for (i = 0; i < s_count && copied < max_count; i++) {
        out_arr[copied++] = s_objs[i];
    }
    db_unlock();
    return copied;
}

uint8_t deck_get_by_room(const char *room, deck_obj_t *out_arr, uint8_t max_count)
{
    uint8_t i, copied = 0;

    if (room == NULL || out_arr == NULL || max_count == 0) {
        return 0;
    }
    db_lock();
    for (i = 0; i < s_count && copied < max_count; i++) {
        if (strcmp(s_objs[i].room, room) == 0) {
            out_arr[copied++] = s_objs[i];
        }
    }
    db_unlock();
    return copied;
}

uint8_t deck_get_pinned(deck_obj_t *out_arr, uint8_t max_count)
{
    uint8_t i, copied = 0;

    if (out_arr == NULL || max_count == 0) {
        return 0;
    }
    db_lock();
    for (i = 0; i < s_count && copied < max_count; i++) {
        if (s_objs[i].pinned && s_objs[i].type != DECK_TYPE_SETTINGS) {
            out_arr[copied++] = s_objs[i];
        }
    }
    db_unlock();
    return copied;
}

uint8_t deck_get_pinned_ids(deck_id_t *out_ids, uint8_t max_count)
{
    uint8_t i, copied = 0;

    if (out_ids == NULL || max_count == 0) {
        return 0;
    }
    db_lock();
    for (i = 0; i < s_count && copied < max_count; i++) {
        if (s_objs[i].pinned && s_objs[i].type != DECK_TYPE_SETTINGS) {
            out_ids[copied++] = s_objs[i].id;
        }
    }
    db_unlock();
    return copied;
}

bool deck_set_pinned(deck_id_t id, bool pinned)
{
    deck_obj_t *o;
    bool changed = false;

    db_lock();
    o = find_id(id);
    if (o != NULL && o->pinned != pinned) {
        o->pinned = pinned;
        bump();
        changed = true;
    }
    db_unlock();
    if (changed) {
        deck_sync_notify();
    }
    return changed;
}

bool deck_delete(deck_id_t id)
{
    uint8_t i, j;
    bool found = false;

    db_lock();
    for (i = 0; i < s_count; i++) {
        if (s_objs[i].id == id) {
            found = true;
            for (j = i; j + 1 < s_count; j++) {
                s_objs[j] = s_objs[j + 1];
            }
            s_count--;
            bump();
            break;
        }
    }
    db_unlock();
    return found;
}

static void merge_restored_obj(deck_obj_t *dst, const deck_obj_t *src)
{
    dst->attr = src->attr;
    if (dst->type == DECK_TYPE_FOCUS) deck_focus_reset_runtime(&dst->attr.focus);
    copy_str(dst->room, DECK_NAME_LEN, src->room);
    dst->pinned = src->pinned;
    dst->seq++;
}

static void insert_restored_obj(const deck_obj_t *src)
{
    if (s_count >= DECK_OBJ_MAX) {
        return;
    }
    s_objs[s_count] = *src;
    if (s_objs[s_count].type == DECK_TYPE_FOCUS) deck_focus_reset_runtime(&s_objs[s_count].attr.focus);
    if (s_objs[s_count].id >= s_next_id) {
        s_next_id = s_objs[s_count].id;
    }
    s_objs[s_count].seq = 1;
    s_count++;
}

void deck_restore_objects(const deck_obj_t *objs, uint8_t count)
{
    uint8_t i;

    if (objs == NULL || count == 0) {
        return;
    }
    db_lock();
    for (i = 0; i < count; i++) {
        deck_obj_t *ex = find_named(objs[i].type, objs[i].name);
        if (ex != NULL) {
            merge_restored_obj(ex, &objs[i]);
        } else {
            insert_restored_obj(&objs[i]);
        }
    }
    bump();
    db_unlock();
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

static void enqueue_user_job(deck_id_t id, deck_type_t type, deck_act_t act, const deck_act_arg_t *arg)
{
    static uint32_t s_req_seq = 0;
    hub_job_t job;

    if (type == DECK_TYPE_SETTINGS || type == DECK_TYPE_FOCUS || type == DECK_TYPE_CAMERA) {
        return;
    }
    memset(&job, 0, sizeof(job));
    job.req_seq = ++s_req_seq;
    job.obj_id = id;
    job.obj_type = type;
    job.act = act;
    if (arg != NULL) {
        job.arg = *arg;
    }
    (void)hub_enqueue_action(&job);
}

bool deck_action(deck_id_t id, deck_act_t act, const deck_act_arg_t *arg)
{
    deck_obj_t *o;
    deck_type_t type = DECK_TYPE_NONE;
    bool dirty = false;
    uint8_t bl = 0;
    bool set_bl = false;

    if (act == DECK_ACT_NONE) {
        return false;
    }
    db_lock();
    o = find_id(id);
    if (o != NULL) {
        type = o->type;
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
    if (dirty) {
        if (deck_sync_is_persisted_act(act)) {
            deck_sync_notify();
        }
        enqueue_user_job(id, type, act, arg);
        if (act == DECK_ACT_SCAN_WIFI && s_wifi_boot_pending) {
            deck_wifi_boot_reconnect();
        }
    }
    return dirty;
}

bool deck_ingest(deck_id_t id, const deck_obj_t *patch)
{
    deck_obj_t *o;
    uint32_t old_seq;

    if (patch == NULL || id == DECK_ID_NONE) {
        return false;
    }
    db_lock();
    o = find_id(id);
    if (o == NULL) {
        db_unlock();
        ESP_LOGW("DECK", "Ingest dropped: object %u not found", id);
        return false;
    }
    if (patch->seq < o->seq) {
        ESP_LOGW("DECK", "Ingest discarded stale update for '%s' (patch_seq=%" PRIu32 " < cur_seq=%" PRIu32 ")",
                 o->name, patch->seq, o->seq);
        db_unlock();
        return false;
    }
    old_seq = o->seq;
    o->attr = patch->attr;
    o->seq++;
    bump();
    db_unlock();

    ESP_LOGI("DECK", "Ingest accepted update for '%s' (seq %" PRIu32 " -> %" PRIu32 ")",
             o->name, old_seq, o->seq);
    return true;
}
