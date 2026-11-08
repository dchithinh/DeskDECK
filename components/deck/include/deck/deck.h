#ifndef DECK_DECK_H
#define DECK_DECK_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DECK_SSID_LEN 32
#define DECK_TRACK_LEN 32
#define DECK_ARTIST_LEN 32
#define DECK_GREET_LEN 24

typedef struct {
    uint32_t seq;
    uint8_t hour;
    uint8_t minute;
    char greeting[DECK_GREET_LEN];
    int weather_c;
    bool wifi_on;
    char wifi_ssid[DECK_SSID_LEN];
    uint8_t battery_pct;
    uint8_t device_count;
    bool lights;
    bool fan;
    int temp_c;
    int target_c;
    uint8_t brightness;
    bool playing;
    char track[DECK_TRACK_LEN];
    char artist[DECK_ARTIST_LEN];
    uint16_t pos_s;
    uint16_t len_s;
    uint16_t focus_remain_s;
    uint16_t focus_len_s;
    bool focus_run;
} deck_snapshot_t;

void deck_init(void);
void deck_poll(void);
void deck_get(deck_snapshot_t *out);

void deck_toggle_lights(void);
void deck_toggle_fan(void);
void deck_set_target_c(int delta);
void deck_set_brightness(uint8_t pct);
void deck_apply_evening(void);
void deck_toggle_play(void);
void deck_skip_track(int dir);
void deck_focus_set_min(uint8_t minutes);
void deck_focus_toggle_run(void);
void deck_focus_pause(void);
void deck_focus_reset(void);
void deck_focus_skip_s(uint16_t sec);

#ifdef __cplusplus
}
#endif

#endif
