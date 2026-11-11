#include "board/board.h"
#include "deck/deck.h"
#include "deck/deck_hub.h"
#include "hal/hal.h"
#include "esp_log.h"

#include <assert.h>
#include <stdio.h>
#include <windows.h>

static int s_published_count = 0;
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
    arg.b = true;
    ok = deck_action(lid, DECK_ACT_SET_ON, &arg);
    assert(ok);
    ok = deck_get_obj(lid, &obj);
    assert(ok && obj.attr.light.on == true);

    /* Wait for hub background worker thread to dispatch */
    Sleep(100);
    assert(s_published_count == 1);
    assert(strstr(s_last_payload, "\"ON\"") != NULL);
    printf("[PASS] Light action mutated RAM and published to hub outbox successfully!\n");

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

    printf("\n=======================================================\n");
    printf("ALL 5 ARCHITECTURAL TESTS PASSED CLEANLY!\n");
    printf("=======================================================\n\n");

    /* Clean up test artifacts so deskdeck_sim.json does not pollute simulator */
    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");

    return 0;
}
