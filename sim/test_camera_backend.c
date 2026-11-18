#include "board/board.h"
#include "deck/deck.h"
#include "deck_storage_json.h"
#include "hal/hal.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    deck_camera_config_t valid = {
        .host = "192.168.1.50",
        .port = 8081,
        .path = "/",
    };

    (void)remove("deskdeck_sim.json");
    (void)remove("deskdeck_sim.cfg");
    assert(board_init());
    assert(board_display_start());
    assert(hw_init());
    deck_init();

    assert(deck_type_from_str("camera") == DECK_TYPE_CAMERA);
    assert(deck_type_to_str(DECK_TYPE_CAMERA)[0] == 'c');
    assert(deck_camera_config_validate(&valid));
    valid.port = 0;
    assert(!deck_camera_config_validate(&valid));
    {
        deck_id_t camera = deck_create(DECK_TYPE_CAMERA, "Office camera");
        deck_obj_t object;
        deck_obj_t restored[1] = {{0}};
        hw_persisted_settings_t settings = { .version = HW_STORAGE_VERSION };
        hw_persisted_settings_t loaded_settings;
        char json[DECK_STORAGE_JSON_BUF_MAX];
        uint8_t count = 0;
        valid.port = 8081;
        assert(camera != DECK_ID_NONE);
        assert(deck_camera_set_config(camera, &valid));
        assert(deck_get_obj(camera, &object));
        assert(object.attr.camera.config.port == 8081);
        assert(deck_storage_to_json(&settings, &object, 1, json, sizeof(json)) > 0);
        assert(deck_storage_from_json(json, &loaded_settings, restored, 1, &count));
        assert(count == 1);
        assert(strcmp(restored[0].attr.camera.config.host, "192.168.1.50") == 0);
        assert(restored[0].attr.camera.config.port == 8081);
    }
    printf("Camera backend tests passed\n");
    return 0;
}
