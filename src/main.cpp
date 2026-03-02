/**
 * washer_monitor — Washing Machine End-of-Cycle Detector
 *
 * Hardware: Raspberry Pi Pico W + SW18015P vibration sensor on GP15
 *
 * Detection algorithm (state machine):
 *   IDLE    – accumulate pulses; >= VIBRATION_START_COUNT → RUNNING
 *   RUNNING – each pulse resets the stop-alarm; silence for
 *             VIBRATION_STOP_TIMEOUT_MS → DONE
 *   DONE    – 60 s then back to IDLE
 *
 * All MQTT calls and lwIP work happen exclusively in the main loop,
 * never inside alarm callbacks or the GPIO ISR.
 */

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "log.hh"
#include "config.hpp"
#include "vibration_sensor.hpp"
#include "mqtt_client.hpp"
#include "washer_monitor.hpp"

static bool wifi_connect() {
    LOGI("[WiFi] connecting to SSID: %s", WIFI_SSID);
    int rc = cyw43_arch_wifi_connect_timeout_ms(
        WIFI_SSID, WIFI_PASS,
        CYW43_AUTH_WPA2_AES_PSK,
        WIFI_CONNECT_TIMEOUT_MS);
    if (rc == 0) {
        LOGI("[WiFi] connected");
        return true;
    }
    LOGW("[WiFi] connect failed, rc=%d (will retry in background)", rc);
    return false;
}

int main() {
    stdio_init_all();
    LOGI("[BOOT] Washer Monitor starting");

    VibrationSensor sensor;
    MqttClient      mqtt;
    WasherMonitor   monitor;

    sensor.init(VIBRATION_GPIO);

    if (cyw43_arch_init()) {
        LOGE("[BOOT] cyw43_arch_init() failed — halting");
        while (true) tight_loop_contents();
    }
    cyw43_arch_enable_sta_mode();

    wifi_connect();    // blocking; failure is non-fatal (reconnect loop handles it)
    mqtt.connect();    // async; result arrives via connection callback
    monitor.init(mqtt);

    LOGI("[BOOT] entering main loop");

    while (true) {
        if (sensor.poll()) monitor.on_vibration();
        monitor.tick();
        mqtt.tick();
        monitor.update_led();
        sleep_ms(10);
    }

    // unreachable
    cyw43_arch_deinit();
    return 0;
}
