cmake_minimum_required(VERSION 3.20)

project(SAbounce LANGUAGES C CXX)

if (NOT WIN32)
    set(CMAKE_SYSTEM_NAME Windows)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(PLUGIN_SDK_DIR "" CACHE PATH "Path to plugin-sdk")

if (NOT EXISTS "${PLUGIN_SDK_DIR}/plugin_sa/game_sa" OR NOT EXISTS "${PLUGIN_SDK_DIR}/safetyhook")
    message(FATAL_ERROR "PLUGIN_SDK_DIR must point to a plugin-sdk checkout")
endif()

add_library(SAbounce MODULE
    src/main.cpp
    "${PLUGIN_SDK_DIR}/safetyhook/safetyhook.cpp"
    "${PLUGIN_SDK_DIR}/safetyhook/Zydis.c"
)

target_compile_definitions(SAbounce PRIVATE
    GTASA
    PLUGIN_SGV_10US
    _X86_
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

target_include_directories(SAbounce PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${PLUGIN_SDK_DIR}/plugin_sa/game_sa"
    "${PLUGIN_SDK_DIR}/plugin_sa/game_sa/rw"
    "${PLUGIN_SDK_DIR}/safetyhook"
)

set_target_properties(SAbounce PROPERTIES
    PREFIX ""
    SUFFIX ".asi"
    OUTPUT_NAME "SAbounce"
)

if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(SAbounce PRIVATE -static -static-libgcc -static-libstdc++ -Wl,--kill-at)
endif()

target_link_libraries(SAbounce PRIVATE ntdll)
