cmake_minimum_required(VERSION 3.16)
project(deskdeck_sim C CXX)

# sim/run.ps1 builds and launches this exact directory.  Force the value so a
# stale CMake cache cannot redirect the executable to another folder.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" CACHE PATH
    "Simulator executable output directory" FORCE)

if(NOT DEFINED DECK_STORAGE_FORMAT_JSON)
    set(DECK_STORAGE_FORMAT_JSON 1)
endif()
add_compile_definitions(DECK_STORAGE_FORMAT_JSON=${DECK_STORAGE_FORMAT_JSON})

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(DESKDECK_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(LVGL_DIR ${DESKDECK_ROOT}/managed_components/lvgl__lvgl)
set(LV_CONF_OUT ${CMAKE_CURRENT_BINARY_DIR}/lv_conf.h)

file(READ ${LVGL_DIR}/lv_conf_template.h LV_CONF)
string(REPLACE "#if 0 /* Set this to \"1\" to enable content */" "#if 1"
       LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_USE_STDLIB_MALLOC LV_STDLIB_BUILTIN"
       "#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_USE_STDLIB_STRING LV_STDLIB_BUILTIN"
       "#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_USE_STDLIB_SPRINTF LV_STDLIB_BUILTIN"
       "#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_DEF_REFR_PERIOD 33" "#define LV_DEF_REFR_PERIOD 16"
       LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_FONT_MONTSERRAT_16 0" "#define LV_FONT_MONTSERRAT_16 1"
       LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_FONT_MONTSERRAT_20 0" "#define LV_FONT_MONTSERRAT_20 1"
       LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_FONT_MONTSERRAT_28 0" "#define LV_FONT_MONTSERRAT_28 1"
       LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_FONT_MONTSERRAT_48 0" "#define LV_FONT_MONTSERRAT_48 1"
       LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_USE_SDL 0" "#define LV_USE_SDL 1" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_USE_TJPGD 0" "#define LV_USE_TJPGD 1" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_USE_SNAPSHOT 0" "#define LV_USE_SNAPSHOT 1" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_GRADIENT_MAX_STOPS 2" "#define LV_GRADIENT_MAX_STOPS 8"
       LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_USE_DRAW_SW_COMPLEX_GRADIENTS 0"
       "#define LV_USE_DRAW_SW_COMPLEX_GRADIENTS 1" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565"
       "#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_XRGB8888" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_USE_FS_MEMFS 0" "#define LV_USE_FS_MEMFS 1" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_FS_MEMFS_LETTER 0" "#define LV_FS_MEMFS_LETTER 65" LV_CONF "${LV_CONF}")
string(REPLACE "#define LV_SDL_ACCELERATED 1" "#define LV_SDL_ACCELERATED 0"
       LV_CONF "${LV_CONF}")
if(EXISTS ${LV_CONF_OUT})
    file(READ ${LV_CONF_OUT} LV_CONF_OLD)
endif()
if(NOT LV_CONF_OLD STREQUAL LV_CONF)
    file(WRITE ${LV_CONF_OUT} "${LV_CONF}")
endif()

set(LV_BUILD_CONF_PATH ${LV_CONF_OUT} CACHE PATH "" FORCE)
set(CONFIG_LV_USE_SDL ON CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(LV_FETCH_DEPENDENCIES ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_X11 OFF CACHE BOOL "" FORCE)
set(SDL_WAYLAND OFF CACHE BOOL "" FORCE)
set(SDL_KMSDRM OFF CACHE BOOL "" FORCE)
set(SDL_OPENGLES OFF CACHE BOOL "" FORCE)

add_subdirectory(${LVGL_DIR} ${CMAKE_CURRENT_BINARY_DIR}/lvgl)

add_executable(deskdeck_sim
    main.c
    board_host.c
    hw_host.c
    ${DESKDECK_ROOT}/components/hw/src/hal_storage_json.c
    ${DESKDECK_ROOT}/components/deck/src/deck.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
    ${DESKDECK_ROOT}/components/deck/src/deck_sync.c
    ${DESKDECK_ROOT}/components/deck/src/deck_hub.c
    ${DESKDECK_ROOT}/components/deck/src/deck_storage_json.c
    ${DESKDECK_ROOT}/components/weather/src/weather.c
    ${DESKDECK_ROOT}/components/ui/src/ui.c
    ${DESKDECK_ROOT}/components/ui/src/ui_theme.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_dm_11.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_dm_14.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_dm_16.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_dm_18.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_home_title.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_home_button.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_home_section.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_home_brand.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_home_meta.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_dm_bold_11.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_11.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_13.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_16.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_19.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_22.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_24.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_26.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_34.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_38.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_40.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_fredoka_15.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_dm_bold_12.c
    ${DESKDECK_ROOT}/components/ui/src/ui_focus_art.c
    ${DESKDECK_ROOT}/components/ui/src/ui_weather_art.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_12.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_16.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_22.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_27.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_42.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_48.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_54.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_68.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_128.c
    ${DESKDECK_ROOT}/components/ui/src/ui_font_sg_174.c
    ${DESKDECK_ROOT}/components/ui/src/ui_icons.c
    ${DESKDECK_ROOT}/components/ui/src/ui_home_art.c
    ${DESKDECK_ROOT}/components/ui/src/ui_crew_art.c
    ${DESKDECK_ROOT}/components/ui/src/ui_camera_stub.c
    ${DESKDECK_ROOT}/components/ui/src/ui_chrome.c
    ${DESKDECK_ROOT}/components/ui/src/ui_sleep.c
    ${DESKDECK_ROOT}/components/ui/src/ui_widgets.c
    ${DESKDECK_ROOT}/components/ui/src/ui_sm.c
    ${DESKDECK_ROOT}/components/ui/src/ui_scr_table.c
    ${DESKDECK_ROOT}/components/ui/src/scr_home.c
    ${DESKDECK_ROOT}/components/ui/src/scr_focus.c
    ${DESKDECK_ROOT}/components/ui/src/scr_room.c
    ${DESKDECK_ROOT}/components/ui/src/scr_music.c
    ${DESKDECK_ROOT}/components/ui/src/scr_settings.c
    ${DESKDECK_ROOT}/components/ui/src/scr_camera.c
    ${DESKDECK_ROOT}/components/ui/src/scr_weather.c
    ${DESKDECK_ROOT}/components/ui/src/scr_crew.c
    ${DESKDECK_ROOT}/components/camera/src/camera_client.c
)

target_include_directories(deskdeck_sim PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${LVGL_DIR}/src
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
    ${DESKDECK_ROOT}/components/ui/include
    ${DESKDECK_ROOT}/components/ui/src
)

target_compile_definitions(deskdeck_sim PRIVATE
    UI_SIM=1
    WEATHER_LIVE_HTTP=1
    SDL_MAIN_HANDLED=1
)

target_link_libraries(deskdeck_sim PRIVATE lvgl::lvgl)

if(TARGET SDL2::SDL2-static)
    target_link_libraries(deskdeck_sim PRIVATE SDL2::SDL2-static)
elseif(TARGET SDL2::SDL2)
    target_link_libraries(deskdeck_sim PRIVATE SDL2::SDL2)
endif()

if(MINGW)
    target_link_libraries(deskdeck_sim PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid winhttp)
    target_link_options(deskdeck_sim PRIVATE -mwindows)
elseif(WIN32)
    target_link_libraries(deskdeck_sim PRIVATE winhttp)
endif()

add_executable(test_pipeline
    test_pipeline.c
    board_host.c
    hw_host.c
    ${DESKDECK_ROOT}/components/hw/src/hal_storage_json.c
    ${DESKDECK_ROOT}/components/deck/src/deck.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
    ${DESKDECK_ROOT}/components/deck/src/deck_sync.c
    ${DESKDECK_ROOT}/components/deck/src/deck_hub.c
    ${DESKDECK_ROOT}/components/deck/src/deck_storage_json.c
)
add_executable(test_focus_backend
    test_focus_backend.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
)
add_executable(test_camera_backend
    test_camera_backend.c
    board_host.c
    hw_host.c
    ${DESKDECK_ROOT}/components/hw/src/hal_storage_json.c
    ${DESKDECK_ROOT}/components/deck/src/deck.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
    ${DESKDECK_ROOT}/components/deck/src/deck_sync.c
    ${DESKDECK_ROOT}/components/deck/src/deck_hub.c
    ${DESKDECK_ROOT}/components/deck/src/deck_storage_json.c
)
add_executable(test_wifi_backend
    test_wifi_backend.c
    board_host.c
    hw_host.c
    ${DESKDECK_ROOT}/components/hw/src/hal_storage_json.c
    ${DESKDECK_ROOT}/components/deck/src/deck.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
    ${DESKDECK_ROOT}/components/deck/src/deck_sync.c
    ${DESKDECK_ROOT}/components/deck/src/deck_hub.c
    ${DESKDECK_ROOT}/components/deck/src/deck_storage_json.c
)
add_executable(test_idle_settings
    test_idle_settings.c
    board_host.c
    hw_host.c
    ${DESKDECK_ROOT}/components/hw/src/hal_storage_json.c
    ${DESKDECK_ROOT}/components/deck/src/deck.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
    ${DESKDECK_ROOT}/components/deck/src/deck_sync.c
    ${DESKDECK_ROOT}/components/deck/src/deck_hub.c
    ${DESKDECK_ROOT}/components/deck/src/deck_storage_json.c
)
add_executable(test_weather_backend
    test_weather_backend.c
    board_host.c
    hw_host.c
    ${DESKDECK_ROOT}/components/hw/src/hal_storage_json.c
    ${DESKDECK_ROOT}/components/deck/src/deck.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
    ${DESKDECK_ROOT}/components/deck/src/deck_sync.c
    ${DESKDECK_ROOT}/components/deck/src/deck_hub.c
    ${DESKDECK_ROOT}/components/deck/src/deck_storage_json.c
)
add_executable(test_weather_fetch
    test_weather_fetch.c
    board_host.c
    hw_host.c
    ${DESKDECK_ROOT}/components/hw/src/hal_storage_json.c
    ${DESKDECK_ROOT}/components/deck/src/deck.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
    ${DESKDECK_ROOT}/components/deck/src/deck_sync.c
    ${DESKDECK_ROOT}/components/deck/src/deck_hub.c
    ${DESKDECK_ROOT}/components/deck/src/deck_storage_json.c
    ${DESKDECK_ROOT}/components/weather/src/weather.c
)
add_executable(test_time_sync
    test_time_sync.c
    ${DESKDECK_ROOT}/components/board/src/board_time_sync_policy.c
)
add_executable(test_camera_decode
    test_camera_decode.c
    ${DESKDECK_ROOT}/components/camera/src/camera_decode.c
)
target_include_directories(test_camera_decode PRIVATE
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
)
target_compile_options(test_camera_decode PRIVATE -UNDEBUG)
add_executable(test_camera_stream
    test_camera_stream.c
    ${DESKDECK_ROOT}/components/camera/src/camera_stream.c
)
target_include_directories(test_camera_stream PRIVATE
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
)
target_compile_options(test_camera_stream PRIVATE -UNDEBUG)
target_include_directories(test_time_sync PRIVATE
    ${DESKDECK_ROOT}/components/board/src
)
target_compile_options(test_time_sync PRIVATE -UNDEBUG)
target_compile_options(test_focus_backend PRIVATE -UNDEBUG)
target_compile_options(test_camera_backend PRIVATE -UNDEBUG)
target_compile_definitions(test_camera_backend PRIVATE UI_SIM=1)
target_compile_options(test_wifi_backend PRIVATE -UNDEBUG)
target_compile_definitions(test_wifi_backend PRIVATE UI_SIM=1)
target_compile_options(test_weather_backend PRIVATE -UNDEBUG)
target_compile_definitions(test_weather_backend PRIVATE UI_SIM=1)
target_compile_options(test_weather_fetch PRIVATE -UNDEBUG)
target_compile_definitions(test_weather_fetch PRIVATE UI_SIM=1)
target_include_directories(test_focus_backend PRIVATE
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/deck/src
)
target_include_directories(test_camera_backend PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/deck/src
)
target_include_directories(test_wifi_backend PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/deck/src
)
target_include_directories(test_idle_settings PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/deck/src
)
target_compile_options(test_idle_settings PRIVATE -UNDEBUG)
target_compile_definitions(test_idle_settings PRIVATE UI_SIM=1)
target_include_directories(test_weather_backend PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/deck/src
)
target_include_directories(test_weather_fetch PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/deck/src
    ${DESKDECK_ROOT}/components/weather/include
)
target_include_directories(test_pipeline PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/deck/src
)
target_compile_options(test_pipeline PRIVATE -UNDEBUG)

add_executable(test_focus_binary
    test_focus_binary.c
    board_host.c
    hw_host.c
    ${DESKDECK_ROOT}/components/hw/src/hal_storage_json.c
    ${DESKDECK_ROOT}/components/deck/src/deck.c
    ${DESKDECK_ROOT}/components/deck/src/deck_focus.c
    ${DESKDECK_ROOT}/components/deck/src/deck_sync.c
    ${DESKDECK_ROOT}/components/deck/src/deck_hub.c
    ${DESKDECK_ROOT}/components/deck/src/deck_storage_json.c
)
target_include_directories(test_focus_binary PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/deck/src
)
target_compile_definitions(test_focus_binary PRIVATE UI_SIM=1)
target_compile_options(test_focus_binary PRIVATE -UNDEBUG)
if(MINGW)
    target_link_libraries(test_focus_binary PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
endif()
target_compile_definitions(test_pipeline PRIVATE
    UI_SIM=1
)

get_target_property(DESKDECK_SIM_SOURCES deskdeck_sim SOURCES)
list(REMOVE_ITEM DESKDECK_SIM_SOURCES "main.c")
add_executable(test_focus_layout
    test_focus_layout.c
    ${DESKDECK_SIM_SOURCES}
)
add_executable(test_camera_ui
    test_camera_ui.c
    ${DESKDECK_SIM_SOURCES}
)
add_executable(test_wifi_ui
    test_wifi_ui.c
    ${DESKDECK_SIM_SOURCES}
)
add_executable(test_weather_ui
    test_weather_ui.c
    ${DESKDECK_SIM_SOURCES}
)
add_executable(test_idle_ui
    test_idle_ui.c
    ${DESKDECK_SIM_SOURCES}
)
add_executable(render_ui
    render_ui.c
    ${DESKDECK_SIM_SOURCES}
)
target_include_directories(render_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
    ${DESKDECK_ROOT}/components/ui/include
    ${DESKDECK_ROOT}/components/ui/src
)
target_compile_definitions(render_ui PRIVATE UI_SIM=1 SDL_MAIN_HANDLED=1)
target_link_libraries(render_ui PRIVATE lvgl::lvgl)
add_executable(test_display_sleep
    test_display_sleep.c
    ${DESKDECK_SIM_SOURCES}
)
target_include_directories(test_display_sleep PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
    ${DESKDECK_ROOT}/components/ui/include
    ${DESKDECK_ROOT}/components/ui/src
)
target_compile_definitions(test_display_sleep PRIVATE UI_SIM=1 SDL_MAIN_HANDLED=1)
target_compile_options(test_display_sleep PRIVATE -UNDEBUG)
target_link_libraries(test_display_sleep PRIVATE lvgl::lvgl)
target_include_directories(test_focus_layout PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
    ${DESKDECK_ROOT}/components/ui/include
    ${DESKDECK_ROOT}/components/ui/src
)
target_compile_definitions(test_focus_layout PRIVATE
    UI_SIM=1
    SDL_MAIN_HANDLED=1
)
target_link_libraries(test_focus_layout PRIVATE lvgl::lvgl)
target_include_directories(test_camera_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
    ${DESKDECK_ROOT}/components/ui/include
    ${DESKDECK_ROOT}/components/ui/src
)
target_compile_definitions(test_camera_ui PRIVATE
    UI_SIM=1
    SDL_MAIN_HANDLED=1
)
target_compile_options(test_camera_ui PRIVATE -UNDEBUG)
target_link_libraries(test_camera_ui PRIVATE lvgl::lvgl)
target_include_directories(test_wifi_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
    ${DESKDECK_ROOT}/components/ui/include
    ${DESKDECK_ROOT}/components/ui/src
)
target_compile_definitions(test_wifi_ui PRIVATE
    UI_SIM=1
    SDL_MAIN_HANDLED=1
)
target_compile_options(test_wifi_ui PRIVATE -UNDEBUG)
target_link_libraries(test_wifi_ui PRIVATE lvgl::lvgl)
target_include_directories(test_weather_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
    ${DESKDECK_ROOT}/components/ui/include
    ${DESKDECK_ROOT}/components/ui/src
)
target_compile_definitions(test_weather_ui PRIVATE
    UI_SIM=1
    SDL_MAIN_HANDLED=1
)
target_compile_options(test_weather_ui PRIVATE -UNDEBUG)
target_link_libraries(test_weather_ui PRIVATE lvgl::lvgl)
target_include_directories(test_idle_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DESKDECK_ROOT}/components/board/include
    ${DESKDECK_ROOT}/components/hw/include
    ${DESKDECK_ROOT}/components/hw/src
    ${DESKDECK_ROOT}/components/deck/include
    ${DESKDECK_ROOT}/components/weather/include
    ${DESKDECK_ROOT}/components/camera/include
    ${DESKDECK_ROOT}/components/ui/include
    ${DESKDECK_ROOT}/components/ui/src
)
target_compile_definitions(test_idle_ui PRIVATE
    UI_SIM=1
    SDL_MAIN_HANDLED=1
)
target_compile_options(test_idle_ui PRIVATE -UNDEBUG)
target_link_libraries(test_idle_ui PRIVATE lvgl::lvgl)
if(MINGW)
    target_link_libraries(test_idle_settings PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
    target_link_libraries(test_pipeline PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
    target_link_libraries(test_wifi_backend PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
    target_link_libraries(test_display_sleep PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
    target_link_libraries(test_camera_ui PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
    target_link_libraries(test_wifi_ui PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
    target_link_libraries(test_weather_ui PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
    target_link_libraries(test_idle_ui PRIVATE mingw32 winmm imm32 version setupapi cfgmgr32 ole32 oleaut32 uuid)
endif()

