idf_component_register(
    SRCS
        "src/hal.c"
        "src/hal_storage_json.c"
    INCLUDE_DIRS "include"
    REQUIRES board
)
