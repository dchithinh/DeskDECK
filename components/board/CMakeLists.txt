idf_component_register(
    SRCS
        "src/board.c"
        "src/board_i2c.c"
        "src/board_display.c"
        "src/board_rtc.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "src"
    REQUIRES driver esp32_s3_touch_lcd_4 esp_lcd esp_lcd_touch
)
