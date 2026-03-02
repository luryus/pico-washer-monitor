cmake_minimum_required(VERSION 3.17)

# MUST come before pico_sdk_import so the SDK targets pico_w correctly
set(PICO_BOARD pico_w CACHE STRING "")

# SDK is vendored as a git submodule; no PICO_SDK_PATH env var needed.
set(PICO_SDK_PATH ${CMAKE_CURRENT_SOURCE_DIR}/pico-sdk)
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(washer_monitor C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

add_executable(washer_monitor src/main.cpp)

# ---------------------------------------------------------------------------
# Build-time credentials and tunables — all baked in, no runtime config
# ---------------------------------------------------------------------------
set(WIFI_SSID                    ""      CACHE STRING "WiFi SSID")
set(WIFI_PASS                    ""      CACHE STRING "WiFi password")
set(MQTT_SERVER                  ""      CACHE STRING "MQTT broker IP (dotted decimal)")
set(MQTT_PORT                  1883      CACHE STRING "MQTT broker port")
set(MQTT_USER                    ""      CACHE STRING "MQTT username (empty = anonymous)")
set(MQTT_PASS                    ""      CACHE STRING "MQTT password  (empty = anonymous)")
set(VIBRATION_STOP_TIMEOUT_MS  180000   CACHE STRING "No-vibration window before DONE (ms)")
set(VIBRATION_START_COUNT        5      CACHE STRING "Pulses required to enter RUNNING")

target_compile_definitions(washer_monitor PRIVATE
    WIFI_SSID="${WIFI_SSID}"
    WIFI_PASS="${WIFI_PASS}"
    MQTT_SERVER="${MQTT_SERVER}"
    MQTT_PORT=${MQTT_PORT}
    MQTT_USER="${MQTT_USER}"
    MQTT_PASS="${MQTT_PASS}"
    VIBRATION_STOP_TIMEOUT_MS=${VIBRATION_STOP_TIMEOUT_MS}
    VIBRATION_START_COUNT=${VIBRATION_START_COUNT}
)

# lwipopts.h lives at project root; this ensures lwIP finds it via bare include
target_include_directories(washer_monitor PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(washer_monitor
    pico_stdlib
    pico_cyw43_arch_lwip_threadsafe_background
    pico_lwip_mqtt
    hardware_gpio
)

pico_enable_stdio_usb(washer_monitor 1)
pico_enable_stdio_uart(washer_monitor 1)
pico_add_extra_outputs(washer_monitor)
