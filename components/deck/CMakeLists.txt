idf_component_register(
    SRCS "src/deck.c"
    INCLUDE_DIRS "include"
    REQUIRES hw
    PRIV_REQUIRES esp_timer freertos
)
