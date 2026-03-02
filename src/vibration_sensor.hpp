#pragma once

#include "hardware/gpio.h"
#include "pico/time.h"
#include "config.hpp"

class VibrationSensor {
public:
    inline void init(uint gpio) {
        _gpio     = gpio;
        _instance = this;
        gpio_init(gpio);
        gpio_set_dir(gpio, GPIO_IN);
        gpio_pull_up(gpio);   // internal ~50 kΩ pull-up; no external R needed
        gpio_set_irq_enabled_with_callback(
            gpio, GPIO_IRQ_EDGE_FALL, true, _gpio_irq_trampoline);
    }

    // Returns true once per debounced pulse, then clears the flag.
    inline bool poll() {
        if (!_event) return false;
        _event = false;
        return true;
    }

private:
    volatile bool _event      = false;
    volatile bool _debouncing = false;
    uint          _gpio       = 0;

    // GPIO ISR has no user-data parameter — static instance ptr is unavoidable.
    inline static VibrationSensor *_instance = nullptr;

    static void _gpio_irq_trampoline(uint gpio, uint32_t events) {
        if (!_instance) return;
        if (gpio != _instance->_gpio) return;
        if (!(events & GPIO_IRQ_EDGE_FALL)) return;

        if (_instance->_debouncing) return;   // already counting down; discard bounce

        // Arm debounce one-shot.  Until it fires, further edges are ignored.
        _instance->_debouncing = true;
        add_alarm_in_ms(DEBOUNCE_MS, _debounce_alarm_cb, _instance, false);
    }

    // ud = this (the VibrationSensor instance)
    static int64_t _debounce_alarm_cb(alarm_id_t /*id*/, void *ud) {
        auto *self       = static_cast<VibrationSensor *>(ud);
        self->_debouncing = false;
        self->_event      = true;
        return 0;   // do not reschedule
    }
};
