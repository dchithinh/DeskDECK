cmake_minimum_required(VERSION 3.16)
set(IDF_TARGET esp32s3)

if(NOT DEFINED DECK_STORAGE_FORMAT_JSON)
    set(DECK_STORAGE_FORMAT_JSON 1)
endif()
add_compile_definitions(DECK_STORAGE_FORMAT_JSON=${DECK_STORAGE_FORMAT_JSON})

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(DeskDECK)
