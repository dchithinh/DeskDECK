idf_component_register(SRCS "src/camera_stream.c" "src/camera_client.c" "src/camera_decode.c"
    INCLUDE_DIRS "include" REQUIRES deck PRIV_REQUIRES esp_http_client freertos heap lvgl esp_new_jpeg)
