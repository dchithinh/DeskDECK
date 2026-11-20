idf_component_register(
    SRCS
        "src/board.c"
        "src/board_i2c.c"
        "src/board_display.c"
        "src/board_buzzer.c"
        "src/board_rtc.c"
        "src/board_wifi.c"
        "src/board_time_sync.c"
        "src/board_time_sync_policy.c"
        "src/board_storage.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "src"
    REQUIRES driver esp32_s3_touch_lcd_4 esp_lcd esp_lcd_touch esp_wifi esp_netif esp_event nvs_flash esp_system
)
