#include "deck/deck.h"

#include "hal/hal.h"

#include <string.h>
#include <time.h>

static deck_snapshot_t s_snap;
static time_t s_last_tick;

static void bump(void)
{
    s_snap.seq++;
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

static void fill_clock(void)
{
    time_t now;
    struct tm tmv;

    if (!hw_clock_get(&now)) {
        now = time(NULL);
    }
    deck_localtime(now, &tmv);
    s_snap.hour = (uint8_t)tmv.tm_hour;
    s_snap.minute = (uint8_t)tmv.tm_min;
    if (tmv.tm_hour < 12) {
        strncpy(s_snap.greeting, "Good morning", DECK_GREET_LEN - 1);
    } else if (tmv.tm_hour < 18) {
        strncpy(s_snap.greeting, "Good afternoon", DECK_GREET_LEN - 1);
    } else {
        strncpy(s_snap.greeting, "Good evening", DECK_GREET_LEN - 1);
    }
    s_snap.greeting[DECK_GREET_LEN - 1] = '\0';
}

void deck_init(void)
{
    hw_climate_t climate;

    memset(&s_snap, 0, sizeof(s_snap));
    s_snap.weather_c = 23;
    s_snap.temp_c = 23;
    s_snap.target_c = 23;
    s_snap.lights = true;
    s_snap.fan = false;
    s_snap.brightness = hw_backlight_get();
    if (s_snap.brightness < 20) {
        s_snap.brightness = 80;
    }
    s_snap.wifi_on = true;
    strncpy(s_snap.wifi_ssid, "Desk Network", DECK_SSID_LEN - 1);
    s_snap.battery_pct = 75;
    s_snap.device_count = 3;
    strncpy(s_snap.track, "Slow Sunday", DECK_TRACK_LEN - 1);
    strncpy(s_snap.artist, "Lo-Fi Fruits Music", DECK_ARTIST_LEN - 1);
    s_snap.pos_s = 102;
    s_snap.len_s = 198;
    s_snap.focus_len_s = 25 * 60;
    s_snap.focus_remain_s = 25 * 60;
    if (hw_climate_read(&climate) && climate.available) {
        s_snap.temp_c = (int)(climate.temperature_c + 0.5f);
        s_snap.weather_c = s_snap.temp_c;
    }
    fill_clock();
    s_last_tick = time(NULL);
    s_snap.seq = 1;
}

void deck_poll(void)
{
    time_t now = time(NULL);
    bool dirty = false;
    uint8_t prev_h = s_snap.hour;
    uint8_t prev_m = s_snap.minute;

    fill_clock();
    if (prev_h != s_snap.hour || prev_m != s_snap.minute) {
        dirty = true;
    }
    if (now != s_last_tick) {
        s_last_tick = now;
        if (s_snap.focus_run && s_snap.focus_remain_s > 0) {
            s_snap.focus_remain_s--;
            if (s_snap.focus_remain_s == 0) {
                s_snap.focus_run = false;
            }
            dirty = true;
        }
        if (s_snap.playing && s_snap.pos_s < s_snap.len_s) {
            s_snap.pos_s++;
            dirty = true;
        }
    }
    if (dirty) {
        bump();
    }
}

void deck_get(deck_snapshot_t *out)
{
    if (out != NULL) {
        *out = s_snap;
    }
}

void deck_toggle_lights(void)
{
    s_snap.lights = !s_snap.lights;
    bump();
}

void deck_toggle_fan(void)
{
    s_snap.fan = !s_snap.fan;
    bump();
}

void deck_set_target_c(int delta)
{
    int t = s_snap.target_c + delta;
    if (t < 16) {
        t = 16;
    }
    if (t > 30) {
        t = 30;
    }
    s_snap.target_c = t;
    s_snap.temp_c = t;
    bump();
}

void deck_set_brightness(uint8_t pct)
{
    if (pct < 20) {
        pct = 20;
    }
    if (pct > 100) {
        pct = 100;
    }
    s_snap.brightness = pct;
    hw_backlight_set(pct);
    bump();
}

void deck_apply_evening(void)
{
    s_snap.lights = true;
    deck_set_brightness(35);
}

void deck_toggle_play(void)
{
    s_snap.playing = !s_snap.playing;
    bump();
}

void deck_skip_track(int dir)
{
    if (dir < 0) {
        s_snap.pos_s = 0;
    } else {
        s_snap.pos_s = 0;
        strncpy(s_snap.track, "Next mix", DECK_TRACK_LEN - 1);
    }
    bump();
}

void deck_focus_set_min(uint8_t minutes)
{
    s_snap.focus_len_s = (uint16_t)minutes * 60;
    s_snap.focus_remain_s = s_snap.focus_len_s;
    s_snap.focus_run = false;
    bump();
}

void deck_focus_toggle_run(void)
{
    if (s_snap.focus_remain_s == 0) {
        s_snap.focus_remain_s = s_snap.focus_len_s;
    }
    s_snap.focus_run = !s_snap.focus_run;
    bump();
}

void deck_focus_pause(void)
{
    if (s_snap.focus_run) {
        s_snap.focus_run = false;
        bump();
    }
}

void deck_focus_reset(void)
{
    s_snap.focus_remain_s = s_snap.focus_len_s;
    s_snap.focus_run = false;
    bump();
}

void deck_focus_skip_s(uint16_t sec)
{
    if (s_snap.focus_remain_s > sec) {
        s_snap.focus_remain_s = (uint16_t)(s_snap.focus_remain_s - sec);
    } else {
        s_snap.focus_remain_s = 0;
        s_snap.focus_run = false;
    }
    bump();
}
