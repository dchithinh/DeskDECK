#include "board/board.h"
#include "deck/deck.h"
#include "deck_storage_json.h"
#include "hal/hal.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    deck_id_t sid;
    deck_obj_t settings;
    deck_act_arg_t arg;
    hw_persisted_settings_t cfg = { .version = HW_STORAGE_VERSION };
    hw_persisted_settings_t loaded;
    deck_obj_t restored[1] = {{0}};
    uint8_t count = 0;
    char json[DECK_STORAGE_JSON_BUF_MAX];

    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");
    assert(board_init());
    assert(board_display_start());
    assert(hw_init());
    deck_init();

    sid = deck_find(DECK_TYPE_SETTINGS);
    assert(sid != DECK_ID_NONE);
    assert(deck_get_obj(sid, &settings));
    assert(settings.attr.settings.idle.min == 0);
    assert(settings.attr.settings.sleep.min == 10);

    arg.u8 = 2;
    assert(deck_action(sid, DECK_ACT_SET_IDLE, &arg));
    assert(deck_get_obj(sid, &settings));
    assert(settings.attr.settings.idle.min == 2);
    assert(settings.attr.settings.sleep.min == 10);

    cfg.sleep_minutes = settings.attr.settings.sleep.min;
    cfg.idle_minutes = settings.attr.settings.idle.min;
    cfg.backlight_pct = settings.attr.settings.display.backlight_pct;
    assert(deck_storage_to_json(&cfg, &settings, 1, json, sizeof(json)) > 0);
    assert(strstr(json, "\"idle_minutes\": 2") != NULL);

    assert(deck_storage_from_json(
            "{ \"settings\": { \"backlight_pct\": 80, \"sleep_minutes\": 10,"
            " \"night_dim\": true } }",
            &loaded, restored, 1, &count));
    assert(loaded.idle_minutes == 0);
    assert(loaded.sleep_minutes == 10);

    printf("Idle settings tests passed\n");
    return 0;
}
