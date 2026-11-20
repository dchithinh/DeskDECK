#include "board/board.h"
#include "deck/deck.h"
#include "deck/deck_hub.h"
#include "deck_storage_json.h"
#include "hal/hal.h"
#include "esp_log.h"

#include <assert.h>
#include <stdio.h>
#include <windows.h>

static int s_published_count = 0;
extern int sim_sound_count(hw_sound_t sound);
extern void deck_test_time_begin(uint64_t monotonic_ms);
extern void deck_test_time_tick(time_t wall_s, uint64_t monotonic_ms);
static char s_last_topic[64];
static char s_last_payload[128];

static bool test_transport_publish(const char *topic, const char *payload, int qos)
{
    (void)qos;
    s_published_count++;
    strncpy(s_last_topic, topic, sizeof(s_last_topic) - 1);
    strncpy(s_last_payload, payload, sizeof(s_last_payload) - 1);
    printf("--> [TEST HOOK] Published: %s => %s\n", topic, payload);
    return true;
}

static const hub_transport_t s_custom_transport = {
    .name = "Test Transport",
    .init = NULL,
    .connect = NULL,
    .publish = test_transport_publish,
    .disconnect = NULL,
    .status = NULL,
};

int main(void)
{
    deck_id_t lid;
    deck_id_t sid;
    deck_obj_t obj;
    deck_act_arg_t arg;
    bool ok;

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("\n=== RUNNING DESKDECK BACKEND & STORAGE VERIFICATION TESTS ===\n\n");

    /* Remove old test configs */
    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");

    /* 1. Initialize subsystem */
    board_init();
    board_display_start();
    hw_init();
    deck_init();

    {
        deck_obj_t focus = {0};
        deck_obj_t restored[1] = {{0}};
        hw_persisted_settings_t cfg = { .version = HW_STORAGE_VERSION };
        hw_persisted_settings_t loaded_cfg;
        char json[DECK_STORAGE_JSON_BUF_MAX];
        uint8_t count = 0;
        focus.id = 7;
        focus.type = DECK_TYPE_FOCUS;
        strcpy(focus.name, "Focus");
        focus.attr.focus.settings.work_min = 45;
        focus.attr.focus.settings.daily_goal_min = 240;
        focus.attr.focus.settings.auto_start_breaks = false;
        focus.attr.focus.timer.run = true;
        focus.attr.focus.timer.remain_s = 120;
        focus.attr.focus.history.week_key = 20261109;
        focus.attr.focus.history.days[0].date_key = 20261109;
        focus.attr.focus.history.days[0].minutes = 45;
        focus.attr.focus.history.days[0].sessions = 1;
        focus.attr.focus.history.days[0].best_minutes = 45;
        focus.attr.focus.history.days[0].best_hhmm = 1000;
        focus.attr.focus.history.cycle_position = 3;
        assert(deck_storage_to_json(&cfg, &focus, 1, json, sizeof(json)) > 0);
        assert(deck_storage_from_json(json, &loaded_cfg, restored, 1, &count));
        assert(count == 1);
        assert(restored[0].attr.focus.settings.work_min == 45);
        assert(restored[0].attr.focus.settings.daily_goal_min == 240);
        assert(restored[0].attr.focus.history.days[0].minutes == 45);
        assert(restored[0].attr.focus.history.cycle_position == 3);
        focus.attr.focus.history.days[0].best_hhmm = 1061;
        assert(deck_storage_to_json(&cfg, &focus, 1, json, sizeof(json)) > 0);
        assert(deck_storage_from_json(json, &loaded_cfg, restored, 1, &count));
        assert(restored[0].attr.focus.history.week_key == 0);
        {
            deck_obj_t one = {0};
            deck_obj_t back[1] = {{0}};
            uint8_t n = 0;
            one.id = 3;
            one.type = DECK_TYPE_FOCUS;
            strcpy(one.name, "Focus");
            one.attr.focus.settings.work_min = 15;
            one.attr.focus.settings.daily_goal_min = 150;
            one.attr.focus.settings.auto_start_breaks = true;
            one.attr.focus.history.week_key = 20261116;
            one.attr.focus.history.days[4].date_key = 20261120;
            one.attr.focus.history.days[4].minutes = 15;
            one.attr.focus.history.days[4].sessions = 1;
            one.attr.focus.history.days[4].best_minutes = 15;
            one.attr.focus.history.days[4].best_hhmm = 1532;
            one.attr.focus.history.recent_count = 1;
            one.attr.focus.history.recent[0].date_key = 20261120;
            one.attr.focus.history.recent[0].hhmm = 1532;
            one.attr.focus.history.recent[0].minutes = 15;
            assert(deck_storage_to_json(&cfg, &one, 1, json, sizeof(json)) > 0);
            assert(deck_storage_from_json(json, &loaded_cfg, back, 1, &n));
            assert(n == 1);
            assert(back[0].attr.focus.history.week_key == 20261116);
            assert(back[0].attr.focus.history.days[4].minutes == 15);
            assert(back[0].attr.focus.history.recent[0].minutes == 15);
        }
        assert(!deck_storage_from_json("{\"objects\":[{\"id\":1}", &loaded_cfg,
                                       restored, 1, &count));
        {
            deck_obj_t full[DECK_OBJ_MAX] = {{0}};
            deck_obj_t decoded[DECK_OBJ_MAX] = {{0}};
            uint8_t full_count = 0;
            for (uint8_t i = 0; i < DECK_OBJ_MAX; i++) {
                full[i].id = i + 1;
                full[i].type = i == 0 ? DECK_TYPE_FOCUS : DECK_TYPE_LIGHT;
                strcpy(full[i].name, "Long device name 123456");
                strcpy(full[i].room, "Long room name 12345678");
            }
            full[0].attr.focus = focus.attr.focus;
            assert(deck_storage_to_json(&cfg, full, DECK_OBJ_MAX, json, sizeof(json)) > 0);
            assert(deck_storage_from_json(json, &loaded_cfg, decoded, DECK_OBJ_MAX, &full_count));
            assert(full_count == DECK_OBJ_MAX);
        }
    }

    /* Switch to test transport so we can assert on published messages */
    hub_set_transport(&s_custom_transport);

    /* 2. Create devices with room and pinned attributes */
    lid = deck_create_ext(DECK_TYPE_LIGHT, "Ceiling", "Office", true);
    assert(lid != DECK_ID_NONE);
    sid = deck_find(DECK_TYPE_SETTINGS);
    assert(sid != DECK_ID_NONE);

    /* 3. Test user action on Light (should update RAM and enqueue to hub outbox) */
    printf("\n[TEST 1] Trigger user light action...\n");
    memset(&arg, 0, sizeof(arg));
    arg.b = false;
    ok = deck_action(lid, DECK_ACT_SET_ON, &arg);
    assert(ok);
    ok = deck_get_obj(lid, &obj);
    assert(ok && obj.attr.light.on == false);

    /* Wait for hub background worker thread to dispatch */
    Sleep(100);
    assert(s_published_count == 1);
    assert(strstr(s_last_payload, "\"OFF\"") != NULL);
    printf("[PASS] Light action mutated RAM and published to hub outbox successfully!\n");

    {
        deck_id_t fid = deck_create(DECK_TYPE_FOCUS, "Focus");
        deck_obj_t fobj;
        deck_act_arg_t fa = { .u8 = 45 };
        time_t wall = time(NULL);
        struct tm monday = *localtime(&wall);
        monday.tm_mday -= (monday.tm_wday + 6) % 7;
        (void)mktime(&monday);
        uint32_t week_key = (uint32_t)(monday.tm_year + 1900) * 10000u +
                            (uint32_t)(monday.tm_mon + 1) * 100u + (uint32_t)monday.tm_mday;
        assert(fid != DECK_ID_NONE);
        assert(deck_action(fid, DECK_ACT_FOCUS_SET_DURATION, &fa));
        fa.u16 = 210;
        assert(deck_action(fid, DECK_ACT_FOCUS_SET_DAILY_GOAL, &fa));
        fa.b = false;
        assert(deck_action(fid, DECK_ACT_FOCUS_SET_AUTO_BREAK, &fa));
        assert(deck_get_obj(fid, &fobj));
        fobj.attr.focus.history.week_key = week_key;
        fobj.attr.focus.history.days[0].date_key = week_key;
        fobj.attr.focus.history.days[0].minutes = 45;
        fobj.attr.focus.history.days[0].sessions = 1;
        fobj.attr.focus.history.days[0].best_minutes = 45;
        fobj.attr.focus.history.days[0].best_hhmm = 1000;
        assert(deck_ingest(fid, &fobj));
    }

    /* 4. Test Settings change and debounce sync */
    printf("\n[TEST 2] Trigger backlight and sleep changes (testing debounce write)...\n");
    memset(&arg, 0, sizeof(arg));
    arg.u8 = 42;
    ok = deck_action(sid, DECK_ACT_SET_BACKLIGHT, &arg);
    assert(ok);

    memset(&arg, 0, sizeof(arg));
    arg.u8 = 15;
    ok = deck_action(sid, DECK_ACT_SET_SLEEP, &arg);
    assert(ok);

    /* Immediately check file - should NOT exist yet due to 1000ms debounce */
    Sleep(100);
    FILE *f_check = fopen("deskdeck_sim.json", "rb");
    assert(f_check == NULL);
    printf("[PASS] Debounce active: storage file not written yet (< 1000ms)\n");

    /* Wait for debounce timer (1000ms + margin) */
    printf("Waiting 1300ms for debounce timer to settle and write file...\n");
    Sleep(1300);

    /* Verify file exists and has valid JSON */
    f_check = fopen("deskdeck_sim.json", "rb");
    assert(f_check != NULL);
    char json_read[2048] = {0};
    fread(json_read, 1, sizeof(json_read) - 1, f_check);
    fclose(f_check);
    printf("[PASS] Debounce write committed! 'deskdeck_sim.json' contents:\n%s\n", json_read);

    /* 5. Test reboot restoration from storage */
    printf("\n[TEST 3] Simulating device reboot to verify persistence restoration from JSON...\n");
    deck_init();
    sid = deck_find(DECK_TYPE_SETTINGS);
    assert(sid != DECK_ID_NONE);
    deck_obj_t sobj;
    ok = deck_get_obj(sid, &sobj);
    assert(ok);
    assert(sobj.attr.settings.display.backlight_pct == 42);
    assert(sobj.attr.settings.sleep.min == 15);
    {
        deck_id_t fid = deck_find(DECK_TYPE_FOCUS);
        deck_obj_t fobj;
        assert(fid != DECK_ID_NONE && deck_get_obj(fid, &fobj));
        assert(fobj.attr.focus.settings.work_min == 45);
        assert(fobj.attr.focus.settings.daily_goal_min == 210);
        assert(!fobj.attr.focus.settings.auto_start_breaks);
        assert(fobj.attr.focus.history.days[0].minutes == 45);
        assert(fobj.attr.focus.timer.phase == DECK_FOCUS_WORK && !fobj.attr.focus.timer.run);
        assert(fobj.attr.focus.timer.remain_s == 2700);
    }

    /* Verify Light device was automatically restored from objects array in JSON! */
    lid = deck_find_by_name(DECK_TYPE_LIGHT, "Ceiling");
    assert(lid != DECK_ID_NONE);
    ok = deck_get_obj(lid, &obj);
    assert(ok);
    assert(strcmp(obj.name, "Ceiling") == 0);
    assert(strcmp(obj.room, "Office") == 0);
    assert(obj.pinned == true);
    printf("[PASS] Settings + Objects restored from JSON: backlight=%u%%, sleep=%umin, Light='%s' (Room='%s', Pinned=%d)\n",
           sobj.attr.settings.display.backlight_pct, sobj.attr.settings.sleep.min,
           obj.name, obj.room, obj.pinned);

    /* 6. Test Inbound Ingest from Server (DECK_SRC_NET) */
    printf("\n[TEST 4] Simulating inbound ingest update from MQTT broker...\n");
    int pub_before = s_published_count;
    deck_obj_t patch = obj;
    patch.seq = 50;
    patch.attr.light.on = false;
    patch.attr.light.brightness_pct = 20;

    ok = deck_ingest(lid, &patch);
    assert(ok);
    ok = deck_get_obj(lid, &obj);
    assert(ok && obj.attr.light.on == false);
    assert(obj.attr.light.brightness_pct == 20);

    /* Check that ingest did NOT publish back to hub (echo loop prevention) */
    Sleep(100);
    assert(s_published_count == pub_before);
    printf("[PASS] Inbound ingest updated RAM database with zero echo loop!\n");

    /* 7. Test Stale Server Update Rejection (Sequence Revision Guard) */
    printf("\n[TEST 5] Simulating stale out-of-order server response...\n");
    deck_obj_t stale_patch = patch;
    stale_patch.seq = 1; /* Stale sequence number */
    stale_patch.attr.light.on = true;

    ok = deck_ingest(lid, &stale_patch);
    assert(!ok); /* Must be discarded! */
    ok = deck_get_obj(lid, &obj);
    assert(ok && obj.attr.light.on == false); /* Value unchanged */
    printf("[PASS] Stale server update correctly discarded by sequence guard!\n");

    {
        deck_id_t fid = deck_create(DECK_TYPE_FOCUS, "Focus");
        deck_obj_t fobj;
        assert(fid != DECK_ID_NONE && deck_get_obj(fid, &fobj));
        fobj.attr.focus.timer.run = true;
        fobj.attr.focus.timer.remain_s = 1;
        assert(deck_ingest(fid, &fobj));
        Sleep(1300);
        assert(sim_sound_count(HW_SOUND_WORK_END) == 1);
        assert(sim_sound_count(HW_SOUND_SHORT_BREAK_END) == 0);
        assert(deck_get_obj(fid, &fobj));
        assert(fobj.attr.focus.timer.phase == DECK_FOCUS_SHORT_BREAK);
        fobj.attr.focus.timer.remain_s = 1;
        fobj.attr.focus.timer.run = true;
        assert(deck_ingest(fid, &fobj));
        Sleep(1300);
        assert(sim_sound_count(HW_SOUND_SHORT_BREAK_END) == 1);
        assert(deck_get_obj(fid, &fobj));
        fobj.attr.focus.timer.phase = DECK_FOCUS_LONG_BREAK;
        fobj.attr.focus.timer.remain_s = 1;
        fobj.attr.focus.timer.run = true;
        assert(deck_ingest(fid, &fobj));
        Sleep(1300);
        assert(sim_sound_count(HW_SOUND_LONG_BREAK_END) == 1);
        assert(sim_sound_count(HW_SOUND_WORK_END) == 1);
    }

    {
        deck_id_t fid = deck_find(DECK_TYPE_FOCUS);
        deck_obj_t fobj;
        time_t wall = time(NULL);
        assert(deck_get_obj(fid, &fobj));
        fobj.attr.focus.timer.phase = DECK_FOCUS_WORK;
        fobj.attr.focus.timer.run = true;
        fobj.attr.focus.timer.remain_s = 3;
        assert(deck_ingest(fid, &fobj));
        deck_test_time_begin(100000);
        deck_test_time_tick(wall, 100999);
        assert(deck_get_obj(fid, &fobj) && fobj.attr.focus.timer.remain_s == 3);
        deck_test_time_tick(wall, 101000);
        assert(deck_get_obj(fid, &fobj) && fobj.attr.focus.timer.remain_s == 2);
        deck_test_time_tick(wall + 86400, 102000);
        assert(deck_get_obj(fid, &fobj) && fobj.attr.focus.timer.remain_s == 1);
        deck_test_time_tick(wall - 86400, 103000);
        assert(deck_get_obj(fid, &fobj) && fobj.attr.focus.timer.phase == DECK_FOCUS_SHORT_BREAK);
        assert(sim_sound_count(HW_SOUND_WORK_END) == 2);
        printf("[PASS] Pomodoro countdown ignores wall-clock jumps\n");
    }

    printf("\n=======================================================\n");
    printf("ALL 5 ARCHITECTURAL TESTS PASSED CLEANLY!\n");
    printf("=======================================================\n\n");

    /* Clean up test artifacts so deskdeck_sim.json does not pollute simulator */
    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");

    return 0;
}
