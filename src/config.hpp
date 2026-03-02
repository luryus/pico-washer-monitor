#pragma once

#include <stdint.h>
#include "pico/stdlib.h"

// ---------------------------------------------------------------------------
// Build-time configuration (supplied via CMake -D flags)
// ---------------------------------------------------------------------------
#ifndef WIFI_SSID
#  define WIFI_SSID ""
#endif
#ifndef WIFI_PASS
#  define WIFI_PASS ""
#endif
#ifndef MQTT_SERVER
#  define MQTT_SERVER ""
#endif
#ifndef MQTT_PORT
#  define MQTT_PORT 1883
#endif
#ifndef MQTT_USER
#  define MQTT_USER ""
#endif
#ifndef MQTT_PASS
#  define MQTT_PASS ""
#endif
#ifndef VIBRATION_STOP_TIMEOUT_MS
#  define VIBRATION_STOP_TIMEOUT_MS 180000   // 3 minutes
#endif
#ifndef VIBRATION_START_COUNT
#  define VIBRATION_START_COUNT 5
#endif

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------
static constexpr uint     VIBRATION_GPIO             = 15;
static constexpr uint32_t DEBOUNCE_MS                = 15;
static constexpr uint32_t DONE_RESET_DELAY_MS        = 60000;   // 60 s
static constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS    = 30000;
static constexpr uint32_t MQTT_RECONNECT_INTERVAL_MS = 10000;
static constexpr uint32_t WIFI_CHECK_INTERVAL_MS     = 5000;

static constexpr const char *TOPIC_STATUS = "washer/status";
static constexpr const char *TOPIC_ALERT  = "washer/alert";
