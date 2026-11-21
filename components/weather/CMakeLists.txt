idf_component_register(SRCS "src/weather.c"
    INCLUDE_DIRS "include"
    REQUIRES deck
    PRIV_REQUIRES esp_http_client mbedtls heap freertos)
