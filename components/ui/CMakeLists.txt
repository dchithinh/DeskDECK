idf_component_register(
    SRCS
        "src/ui.c"
        "src/ui_theme.c"
        "src/ui_icons.c"
        "src/ui_chrome.c"
        "src/ui_widgets.c"
        "src/ui_sm.c"
        "src/ui_scr_table.c"
        "src/scr_home.c"
        "src/scr_focus.c"
        "src/scr_room.c"
        "src/scr_music.c"
        "src/scr_settings.c"
        "src/scr_add.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "src"
    REQUIRES board hw deck lvgl
)
