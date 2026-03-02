# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Firmware for the Raspberry Pi Pico W that monitors a washing machine via a SW18015P vibration sensor and publishes state changes to an MQTT broker over WiFi. Bare-metal C++17, no RTOS.

## Build Commands

```bash
# Initialize Pico SDK submodule (first-time setup)
git submodule update --init --recursive

# Configure (WiFi/MQTT params are required compile-time defines)
cmake -B build \
  -DWIFI_SSID="MyNetwork" \
  -DWIFI_PASS="password" \
  -DMQTT_SERVER="192.168.1.100"

# Build
cmake --build build

# Output: build/washer_monitor.uf2 — flash via BOOTSEL mode
```

Optional CMake flags: `-DMQTT_PORT=1883`, `-DMQTT_USER=`, `-DMQTT_PASS=`, `-DVIBRATION_STOP_TIMEOUT_MS=180000`, `-DVIBRATION_START_COUNT=5`

There are no unit tests or linting steps.

## Architecture

All core modules are **header-only** (`src/*.hpp`). The main loop in `main.cpp` runs at ~10ms intervals and non-blockingly polls each subsystem in sequence.

### State Machine (`washer_monitor.hpp`)
Three states: **IDLE → RUNNING → DONE → IDLE**
- IDLE: accumulates vibration pulses; transitions to RUNNING after `VIBRATION_START_COUNT` pulses
- RUNNING: each pulse resets a hardware alarm; 180s of silence triggers DONE
- DONE: LED stays solid; auto-resets to IDLE after 60s
- Publishes to MQTT topics `washer/status` and `washer/alert`

### Vibration Sensor (`vibration_sensor.hpp`)
- Monitors GP15 (falling-edge IRQ, internal pull-up)
- ISR only sets a `volatile bool` flag; `poll()` called from main loop reads and clears it
- 15ms debounce window

### MQTT Client (`mqtt_client.hpp`)
- 2-slot publish queue; messages enqueued from state machine, flushed in main loop
- WiFi watchdog every 5s; reconnect backoff of 10s
- Last-will: `washer/status = "offline"`
- All lwIP/MQTT calls wrapped in `cyw43_arch_lwip_begin/end()` for thread safety

### lwIP Configuration (`lwipopts.h`)
Bare-metal (`NO_SYS=1`). `MEMP_NUM_SYS_TIMEOUT` is tuned specifically to avoid hard-faults when the MQTT keep-alive timer registers — do not reduce this value.

### ISR Safety Pattern
ISRs never call lwIP or MQTT APIs directly. They set volatile flags or use hardware alarms; all actual processing is deferred to the main loop.
