#include "board/board.h"
#include "deck/deck.h"
#include "deck_storage_json.h"
#include "hal/hal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

extern void deck_test_time_begin(uint64_t monotonic_ms);
extern void deck_test_time_tick(time_t wall_s, uint64_t monotonic_ms);
extern const char *board_wifi_last_pass_for_test(void);
extern const char *board_wifi_last_ssid_for_test(void);
extern uint32_t board_wifi_connect_count_for_test(void);

static void require(int ok, const char *msg)
{
    if (!ok) {
        fprintf(stderr, "[FAIL] %s\n", msg);
        exit(1);
    }
}

static void wait_radio(void)
{
#if defined(_WIN32)
    Sleep(1300);
#else
    struct timespec ts = {1, 300000000L};
    (void)nanosleep(&ts, NULL);
#endif
    deck_test_time_tick(time(NULL), 200000);
}

static void select_and_connect(deck_id_t sid, const char *ssid, const char *pass)
{
    deck_act_arg_t arg = {0};

    arg.s = ssid;
    require(deck_action(sid, DECK_ACT_SELECT_WIFI, &arg), "select SSID");
    arg.s = pass;
    require(deck_action(sid, DECK_ACT_CONNECT_WIFI, &arg), "connect");
    wait_radio();
}

static void settings_wifi(deck_settings_wifi_t *out)
{
    deck_obj_t obj;

    require(deck_get_obj(deck_find(DECK_TYPE_SETTINGS), &obj), "get settings");
    *out = obj.attr.settings.wifi;
}

int main(void)
{
    deck_id_t sid;
    deck_settings_wifi_t w;
    hw_persisted_settings_t cfg;
    hw_persisted_settings_t loaded;
    deck_obj_t objs[DECK_OBJ_MAX];
    char json[DECK_STORAGE_JSON_BUF_MAX];
    uint8_t count = 0;
    const char *settings_obj;

    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");
    require(board_init(), "board_init");
    require(board_display_start(), "display");
    require(hw_init(), "hw_init");
    deck_init();
    deck_test_time_begin(100000);

    sid = deck_find(DECK_TYPE_SETTINGS);
    require(sid != DECK_ID_NONE, "settings id");
    require(!deck_wifi_login_known("Home"), "Home is unknown at boot");

    select_and_connect(sid, "NetA", "passwordA");
    select_and_connect(sid, "NetB", "passwordB");
    select_and_connect(sid, "NetC", "passwordC");
    select_and_connect(sid, "NetD", "passwordD");
    settings_wifi(&w);
    require(w.saved_count == 4, "four saved logins");
    require(strcmp(w.saved[0].ssid, "NetA") == 0, "slot 0 NetA");
    require(strcmp(w.saved[1].ssid, "NetB") == 0, "slot 1 NetB");
    require(strcmp(w.saved[2].ssid, "NetC") == 0, "slot 2 NetC");
    require(strcmp(w.saved[3].ssid, "NetD") == 0, "slot 3 NetD");
    require(strcmp(w.last_ssid, "NetD") == 0, "last SSID is NetD");
    require(deck_wifi_login_known("NetA"), "NetA known");

    select_and_connect(sid, "NetE", "passwordE");
    settings_wifi(&w);
    require(w.saved_count == 4, "still four after fifth");
    require(strcmp(w.saved[0].ssid, "NetB") == 0, "oldest NetA dropped");
    require(strcmp(w.saved[3].ssid, "NetE") == 0, "NetE appended");
    require(!deck_wifi_login_known("NetA"), "NetA forgotten by rotate");

    select_and_connect(sid, "NetC", "passwordX");
    settings_wifi(&w);
    require(w.saved_count == 4, "update does not add a slot");
    require(strcmp(w.saved[1].ssid, "NetC") == 0, "NetC stays in place");
    require(strcmp(w.saved[1].pass, "passwordX") == 0, "NetC password updated");
    require(strcmp(w.last_ssid, "NetC") == 0, "last SSID is NetC");

    memset(&cfg, 0, sizeof(cfg));
    cfg.version = HW_STORAGE_VERSION;
    cfg.wifi_saved_count = w.saved_count;
    memcpy(cfg.wifi_saved, w.saved, sizeof(cfg.wifi_saved));
    memcpy(cfg.wifi_last_ssid, w.last_ssid, sizeof(cfg.wifi_last_ssid));
    memcpy(cfg.wifi_ssid, w.ssid, sizeof(cfg.wifi_ssid));
    require(deck_storage_to_json(&cfg, NULL, 0, json, sizeof(json)) > 0, "to_json");
    require(strstr(json, "\"wifi_saved\"") != NULL, "json has wifi_saved");
    require(strstr(json, "passwordX") != NULL, "json stores password");
    settings_obj = strstr(json, "\"type\": \"settings\"");
    if (settings_obj != NULL) {
        require(strstr(settings_obj, "passwordX") == NULL,
                "settings object attr has no wifi password");
    }

    memset(&loaded, 0, sizeof(loaded));
    require(deck_storage_from_json(json, &loaded, objs, DECK_OBJ_MAX, &count),
            "from_json");
    require(loaded.wifi_saved_count == 4, "parsed four slots");
    require(strcmp(loaded.wifi_saved[1].pass, "passwordX") == 0, "parsed NetC pass");
    require(strcmp(loaded.wifi_last_ssid, "NetC") == 0, "parsed last_ssid");

    require(deck_storage_from_json(
                    "{\n"
                    "  \"version\": 1,\n"
                    "  \"settings\": {\n"
                    "    \"backlight_pct\": 80,\n"
                    "    \"sleep_minutes\": 10,\n"
                    "    \"night_dim\": true,\n"
                    "    \"wifi_ssid\": \"OldNet\",\n"
                    "    \"wifi_pass\": \"secret12\",\n"
                    "    \"wifi_autoconnect\": true\n"
                    "  },\n"
                    "  \"objects\": []\n"
                    "}\n",
                    &loaded, objs, DECK_OBJ_MAX, &count),
            "legacy json");
    require(loaded.wifi_saved_count == 1, "legacy imports one slot");
    require(strcmp(loaded.wifi_saved[0].ssid, "OldNet") == 0, "legacy ssid");
    require(strcmp(loaded.wifi_saved[0].pass, "secret12") == 0, "legacy pass");

    {
        deck_act_arg_t arg = {.s = "NetB"};
        require(deck_action(sid, DECK_ACT_FORGET_WIFI, &arg), "forget NetB");
    }
    require(!deck_wifi_login_known("NetB"), "NetB forgotten");
    settings_wifi(&w);
    require(w.saved_count == 3, "three slots after forget");

    memset(&cfg, 0, sizeof(cfg));
    cfg.version = HW_STORAGE_VERSION;
    cfg.wifi_saved_count = w.saved_count;
    memcpy(cfg.wifi_saved, w.saved, sizeof(w.saved));
    require(deck_storage_to_json(&cfg, NULL, 0, json, sizeof(json)) > 0, "json after forget");
    require(strstr(json, "NetB") == NULL, "forgotten SSID not in json");

    select_and_connect(sid, "NetFail", "wrong");
    settings_wifi(&w);
    require(w.saved_count == 3, "failed join does not add a slot");

    {
        deck_act_arg_t arg = {0};
        arg.s = "NetC";
        require(deck_action(sid, DECK_ACT_SELECT_WIFI, &arg), "select known");
        arg.s = "";
        require(deck_action(sid, DECK_ACT_CONNECT_WIFI, &arg), "connect saved");
        wait_radio();
        require(strcmp(board_wifi_last_pass_for_test(), "passwordX") == 0,
                "stored password used");
        settings_wifi(&w);
        require(strcmp(w.saved[0].ssid, "NetC") == 0 ||
                        strcmp(w.saved[1].ssid, "NetC") == 0 ||
                        strcmp(w.saved[2].ssid, "NetC") == 0,
                "NetC still stored");
        require(w.saved_count == 3, "saved connect does not add a slot");
    }

    {
        deck_act_arg_t arg = {0};
        uint32_t connects;
        uint8_t i;
        bool saw_open = false;
        bool saw_desk = false;

        arg.s = "NetC";
        (void)deck_action(sid, DECK_ACT_FORGET_WIFI, &arg);
        arg.s = "NetD";
        (void)deck_action(sid, DECK_ACT_FORGET_WIFI, &arg);
        arg.s = "NetE";
        (void)deck_action(sid, DECK_ACT_FORGET_WIFI, &arg);

        select_and_connect(sid, "Desk Network", "password1");
        select_and_connect(sid, "Home 5G", "password2");
        hw_wifi_disconnect();
        connects = board_wifi_connect_count_for_test();
        deck_wifi_boot_reconnect();
        wait_radio();
        require(board_wifi_connect_count_for_test() == connects + 1, "boot starts one connect");
        require(strcmp(board_wifi_last_ssid_for_test(), "Home 5G") == 0,
                "boot prefers last SSID");

        select_and_connect(sid, "MissingNet", "password3");
        hw_wifi_disconnect();
        connects = board_wifi_connect_count_for_test();
        deck_wifi_boot_reconnect();
        wait_radio();
        require(board_wifi_connect_count_for_test() == connects + 1,
                "boot connects a fallback");
        require(strcmp(board_wifi_last_ssid_for_test(), "Desk Network") == 0,
                "boot uses in-range saved when last missing");

        arg.s = "Desk Network";
        (void)deck_action(sid, DECK_ACT_FORGET_WIFI, &arg);
        arg.s = "Home 5G";
        (void)deck_action(sid, DECK_ACT_FORGET_WIFI, &arg);
        arg.s = "MissingNet";
        (void)deck_action(sid, DECK_ACT_FORGET_WIFI, &arg);
        select_and_connect(sid, "GhostNet", "password4");
        hw_wifi_disconnect();
        connects = board_wifi_connect_count_for_test();
        deck_wifi_boot_reconnect();
        require(board_wifi_connect_count_for_test() == connects,
                "no boot connect if none in range");

        require(deck_action(sid, DECK_ACT_SCAN_WIFI, NULL), "scan");
        settings_wifi(&w);
        for (i = 0; i < w.ap_count; i++) {
            if (strcmp(w.aps[i].ssid, "Cafe Open") == 0) {
                require(w.aps[i].open, "Cafe Open is open");
                saw_open = true;
            }
            if (strcmp(w.aps[i].ssid, "Desk Network") == 0) {
                require(!w.aps[i].open, "Desk Network is secured");
                saw_desk = true;
            }
        }
        require(saw_open, "scan lists Cafe Open");
        require(saw_desk, "scan lists Desk Network");
    }

    printf("Wi-Fi backend tests passed\n");
    return 0;
}
