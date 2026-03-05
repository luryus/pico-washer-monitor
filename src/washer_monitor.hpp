#pragma once

#include "pico/time.h"
#include "pico/cyw43_arch.h"
#include "log.hh"
#include "config.hpp"
#include "mqtt_client.hpp"

enum class WasherState { IDLE, RUNNING, DONE };

class WasherMonitor {
public:
    inline void init(MqttClient &mqtt) {
        _mqtt = &mqtt;
    }

    // Call when VibrationSensor::poll() returns true.
    inline void on_vibration() {
        LOGD("Vibration detected");
        switch (_state) {
        case WasherState::IDLE:
            _pulse_count++;
            LOGD("[IDLE] pulse %u / %u", _pulse_count, VIBRATION_START_COUNT);
            if (_pulse_count >= VIBRATION_START_COUNT) {
                _transition_to(WasherState::RUNNING);
            }
            break;

        case WasherState::RUNNING:
            // Reset the stop-alarm — machine is still running.
            if (_stop_alarm_id >= 0) cancel_alarm(_stop_alarm_id);
            _stop_alarm_id = add_alarm_in_ms(
                VIBRATION_STOP_TIMEOUT_MS, _stop_alarm_cb, this, false);
            break;

        case WasherState::DONE:
            // A stray knock during the 60 s cool-down window — ignore.
            break;
        }
    }

    // Processes alarm flags; no lwIP calls — safe to call outside lwIP context.
    inline void tick() {
        if (_stop_fired) {
            _stop_fired = false;
            if (_state == WasherState::RUNNING) {
                _transition_to(WasherState::DONE);
            }
        }
        if (_done_reset_fired) {
            _done_reset_fired = false;
            if (_state == WasherState::DONE) {
                _transition_to(WasherState::IDLE);
            }
        }
    }

    // State-driven LED update called every main-loop tick:
    //   IDLE    → off
    //   RUNNING → fast blink (~250 ms period)
    //   DONE    → solid on
    inline void update_led() {
        switch (_state) {
        case WasherState::IDLE:
            _led_set(false);
            break;

        case WasherState::RUNNING: {
            absolute_time_t now = get_absolute_time();
            if (absolute_time_diff_us(_last_toggle, now) > 250000) {
                _last_toggle = now;
                _blink_state = !_blink_state;
                _led_set(_blink_state);
            }
            break;
        }

        case WasherState::DONE:
            _led_set(true);
            break;
        }
    }

private:
    WasherState     _state          = WasherState::IDLE;
    uint32_t        _pulse_count    = 0;
    volatile alarm_id_t _stop_alarm_id  = -1;   // written from alarm IRQ
    volatile alarm_id_t _done_reset_id  = -1;   // written from alarm IRQ
    volatile bool   _stop_fired     = false;
    volatile bool   _done_reset_fired = false;
    absolute_time_t _last_toggle    = {};   // {} rather than nil_time (not constexpr)
    bool            _blink_state    = false;
    MqttClient     *_mqtt           = nullptr;

    inline void _transition_to(WasherState next) {
        if (!_mqtt) return;
        _state = next;
        switch (next) {
        case WasherState::IDLE:
            LOGI("[STATE] -> IDLE");
            _pulse_count = 0;
            _mqtt->enqueue(TOPIC_STATUS, "idle", true);
            break;

        case WasherState::RUNNING:
            LOGI("[STATE] -> RUNNING");
            _pulse_count = 0;
            if (_stop_alarm_id >= 0) cancel_alarm(_stop_alarm_id);
            _stop_alarm_id = add_alarm_in_ms(
                VIBRATION_STOP_TIMEOUT_MS, _stop_alarm_cb, this, false);
            _mqtt->enqueue(TOPIC_STATUS, "running", true);
            break;

        case WasherState::DONE:
            LOGI("[STATE] -> DONE");
            _stop_alarm_id = -1;   // already fired
            if (_done_reset_id >= 0) cancel_alarm(_done_reset_id);
            _done_reset_id = add_alarm_in_ms(
                DONE_RESET_DELAY_MS, _done_reset_alarm_cb, this, false);
            _mqtt->enqueue(TOPIC_STATUS, "done",             true);
            _mqtt->enqueue(TOPIC_ALERT,  "Laundry is done!", false);
            break;
        }
    }

    static inline void _led_set(bool on) {
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on ? 1 : 0);
    }

    // ud = this; only sets a volatile flag — never calls lwIP/MQTT
    static int64_t _stop_alarm_cb(alarm_id_t /*id*/, void *ud) {
        auto *self        = static_cast<WasherMonitor *>(ud);
        self->_stop_fired  = true;
        self->_stop_alarm_id = -1;
        return 0;   // do not reschedule
    }

    // ud = this; only sets a volatile flag — never calls lwIP/MQTT
    static int64_t _done_reset_alarm_cb(alarm_id_t /*id*/, void *ud) {
        auto *self              = static_cast<WasherMonitor *>(ud);
        self->_done_reset_fired = true;
        self->_done_reset_id    = -1;
        return 0;   // do not reschedule
    }
};
