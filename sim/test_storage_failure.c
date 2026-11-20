#include "board/board.h"
#include "deck/deck.h"
#include "deck_sync.h"
#include "hal/hal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void deck_shutdown_for_test(void);

static void require_true(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "[FAIL] %s\n", message);
        exit(1);
    }
}

int main(void)
{
    deck_obj_t settings;
    deck_id_t sid;
    char buf[256];
    size_t len = 0;

    /* Start from a clean slate: a previous run's snapshot would make the
       "value changed" steps no-ops. */
    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.json.bak");

    require_true(board_storage_init(), "storage backend starts");
    hw_init();
    deck_init();

    sid = deck_find(DECK_TYPE_SETTINGS);
    require_true(sid != DECK_ID_NONE, "settings object exists");
    require_true(deck_get_obj(sid, &settings), "settings are readable");

    /* Make the live data distinctive so a default fallback is detectable. */
    {
        deck_act_arg_t arg = {0};

        arg.u8 = 42;
        require_true(deck_action(sid, DECK_ACT_SET_SLEEP, &arg), "sleep minutes apply");
    }
    require_true(deck_get_obj(sid, &settings), "sleep value is readable");
    require_true(settings.attr.settings.sleep.min == 42, "sleep value is stored");

    /* Flush synchronously, then snapshot the good file as the backup. */
    deck_sync_test_flush();
    require_true(hw_storage_read_raw(hw_storage_get_filename(".json"), buf, sizeof(buf), &len),
                 "primary snapshot was written");
    require_true(len > 0, "primary snapshot is not empty");

    /* A second save must also succeed: FatFs f_rename returns FR_EXIST rather
       than replacing, so repeated commits are the case that broke on device. */
    {
        deck_act_arg_t arg = {0};

        arg.u8 = 21;
        require_true(deck_action(sid, DECK_ACT_SET_SLEEP, &arg), "second sleep change applies");
    }
    deck_sync_test_flush();
    require_true(hw_storage_read_raw(hw_storage_get_filename(".json"), buf, sizeof(buf), &len),
                 "primary snapshot is rewritten on the second save");
    require_true(deck_get_obj(sid, &settings), "settings are readable after second save");
    require_true(settings.attr.settings.sleep.min == 21, "second value is stored");

    require_true(hw_storage_write_raw(hw_storage_get_backup_filename(), buf, len),
                 "backup snapshot is written");

    /* Simulate a torn write: the primary is now truncated garbage. */
    require_true(hw_storage_write_raw(hw_storage_get_filename(".json"),
                                      "{\n  \"version\": 1,\n", 17),
                 "primary is corrupted");

    /* Boot again: the primary is unparseable, the backup is intact. */
    deck_shutdown_for_test();
    deck_init();

    sid = deck_find(DECK_TYPE_SETTINGS);
    require_true(sid != DECK_ID_NONE, "settings object exists after reboot");
    require_true(deck_get_obj(sid, &settings), "settings are readable after reboot");
    require_true(settings.attr.settings.sleep.min == 21,
                 "values recover from the backup instead of defaulting");

    /* Leave no snapshot behind: other tests share this working directory. */
    (void)remove(hw_storage_get_filename(".json"));
    (void)remove(hw_storage_get_backup_filename());

    printf("Storage failure tests passed\n");
    return 0;
}
