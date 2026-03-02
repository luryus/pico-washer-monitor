#pragma once

#include <string.h>
#include "pico/cyw43_arch.h"
#include "log.hh"
#include "lwip/apps/mqtt.h"
#include "lwip/ip_addr.h"
#include "config.hpp"

enum class MqttConnState { DISCONNECTED, CONNECTING, CONNECTED };

class MqttClient {
public:
    inline void connect() {
        _do_connect();
    }

    // Stage a publish to happen as soon as MQTT is (re)connected.
    // Slot 0 is filled first; slot 1 holds an optional second pending message.
    // If both slots are already pending, slot 1 is overwritten (latest wins).
    inline void enqueue(const char *topic, const char *payload, bool retained) {
        Slot &s = _slot[0].pending ? _slot[1] : _slot[0];
        strncpy(s.topic,   topic,   sizeof(s.topic)   - 1);
        strncpy(s.payload, payload, sizeof(s.payload) - 1);
        s.retained = retained;
        s.pending  = true;
    }

    inline bool is_connected() const {
        return _conn_state == MqttConnState::CONNECTED;
    }

    // WiFi watchdog + reconnect backoff + flush pending publishes.
    inline void tick() {
        _maybe_reconnect();
        if (_conn_state == MqttConnState::CONNECTED) {
            _flush_pending();
        }
    }

private:
    mqtt_client_t *_client     = nullptr;
    MqttConnState  _conn_state = MqttConnState::DISCONNECTED;

    struct Slot {
        bool pending  = false;
        bool retained = false;
        char topic[64]    = {};
        char payload[128] = {};
    } _slot[2];

    absolute_time_t _last_mqtt_attempt = {};   // {} rather than nil_time (not constexpr)
    absolute_time_t _last_wifi_check   = {};

    // callbacks use void *arg = this — no static instance ptr needed
    static void _connection_cb(mqtt_client_t * /*client*/, void *arg,
                               mqtt_connection_status_t status)
    {
        auto *self = static_cast<MqttClient *>(arg);
        if (status == MQTT_CONNECT_ACCEPTED) {
            LOGI("[MQTT] connected");
            self->_conn_state = MqttConnState::CONNECTED;
        } else {
            LOGW("[MQTT] connection lost/refused, status=%d", (int)status);
            self->_conn_state = MqttConnState::DISCONNECTED;
        }
        // LED is driven by WasherMonitor::update_led() every tick — no call needed here.
    }

    static void _publish_cb(void *arg, err_t err) {
        if (err != ERR_OK) {
            LOGE("[MQTT] publish error: %d", (int)err);
            static_cast<MqttClient *>(arg)->_conn_state = MqttConnState::DISCONNECTED;
        }
    }

    inline void _do_publish(const char *topic, const char *payload, bool retained) {
        LOGD("[MQTT] publish %s = %s (retain=%d)", topic, payload, (int)retained);
        cyw43_arch_lwip_begin();
        err_t e = mqtt_publish(
            _client,
            topic,
            payload,
            (u16_t)strlen(payload),
            0,                    // QoS 0
            retained ? 1 : 0,
            _publish_cb,
            this);
        cyw43_arch_lwip_end();
        if (e != ERR_OK) {
            LOGE("[MQTT] mqtt_publish returned %d", (int)e);
            _conn_state = MqttConnState::DISCONNECTED;
        }
    }

    inline void _flush_pending() {
        for (auto &s : _slot) {
            if (!s.pending) continue;
            _do_publish(s.topic, s.payload, s.retained);
            s.pending = false;
            if (_conn_state != MqttConnState::CONNECTED) break;  // stop on failure
        }
    }

    inline void _do_connect() {
        if (!_client) {
            _client = mqtt_client_new();
            if (!_client) {
                LOGE("[MQTT] mqtt_client_new() failed");
                return;
            }
        }

        ip_addr_t broker_ip;
        if (!ipaddr_aton(MQTT_SERVER, &broker_ip)) {
            LOGE("[MQTT] invalid MQTT_SERVER address: %s", MQTT_SERVER);
            return;
        }

        struct mqtt_connect_client_info_t ci = {};
        ci.client_id   = "pico_washer";
        ci.keep_alive  = 60;
        ci.will_topic  = TOPIC_STATUS;
        ci.will_msg    = "offline";
        ci.will_retain = 1;
        ci.will_qos    = 0;
        ci.client_user = (strlen(MQTT_USER) > 0) ? MQTT_USER : nullptr;
        ci.client_pass = (strlen(MQTT_PASS) > 0) ? MQTT_PASS : nullptr;

        LOGI("[MQTT] connecting to %s:%d ...", MQTT_SERVER, MQTT_PORT);
        _conn_state        = MqttConnState::CONNECTING;
        _last_mqtt_attempt = get_absolute_time();

        cyw43_arch_lwip_begin();
        err_t e = mqtt_client_connect(
            _client, &broker_ip, MQTT_PORT,
            _connection_cb, this, &ci);
        cyw43_arch_lwip_end();

        if (e != ERR_OK) {
            LOGE("[MQTT] mqtt_client_connect returned %d", (int)e);
            _conn_state = MqttConnState::DISCONNECTED;
        }
    }

    inline void _maybe_reconnect() {
        absolute_time_t now = get_absolute_time();

        // Periodically verify the WiFi link is still up.
        if (absolute_time_diff_us(_last_wifi_check, now) >
                (int64_t)WIFI_CHECK_INTERVAL_MS * 1000)
        {
            _last_wifi_check = now;
            if (cyw43_wifi_link_status(&cyw43_state, CYW43_ITF_STA) < 0) {
                LOGW("[WiFi] link lost, reconnecting...");
                _conn_state = MqttConnState::DISCONNECTED;
                cyw43_arch_wifi_connect_timeout_ms(
                    WIFI_SSID, WIFI_PASS,
                    CYW43_AUTH_WPA2_AES_PSK,
                    WIFI_CONNECT_TIMEOUT_MS);
            }
        }

        if (_conn_state == MqttConnState::DISCONNECTED) {
            if (absolute_time_diff_us(_last_mqtt_attempt, now) >
                    (int64_t)MQTT_RECONNECT_INTERVAL_MS * 1000)
            {
                _do_connect();
            }
        }
    }
};
