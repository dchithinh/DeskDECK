idf_component_register(
    SRCS
        "src/deck.c"
        "src/deck_focus.c"
        "src/deck_sync.c"
        "src/deck_hub.c"
        "src/deck_storage_json.c"
    INCLUDE_DIRS "include"
    REQUIRES hw
    PRIV_REQUIRES esp_timer freertos
)
