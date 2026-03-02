# washer_monitor

Raspberry Pi Pico W firmware that detects washing machine activity via a vibration sensor and publishes the current state (`idle` / `running` / `done`) to an MQTT broker, with an alert message when a cycle finishes.

## Circuitry

| Component | Connection |
|---|---|
| SW18015P vibration sensor | Signal → GP15, VCC → 3V3, GND → GND |

No external pull-up resistor is needed — the Pico's internal pull-up is enabled in software.

## Build

The pico-sdk is included as a git submodule.

```sh
git submodule update --init --recursive
cmake -B build \
  -DWIFI_SSID="..." \
  -DWIFI_PASS="..." \
  -DMQTT_SERVER="192.168.x.x"
cmake --build build
```

Flash `build/washer_monitor.uf2` to the Pico W in the usual way (BOOTSEL button).

## Configuration

All settings are baked in at compile time via CMake `-D` flags.

| Variable | Default | Description |
|---|---|---|
| `WIFI_SSID` | *(required)* | WiFi network name |
| `WIFI_PASS` | *(required)* | WiFi password |
| `MQTT_SERVER` | *(required)* | Broker IP address (dotted decimal) |
| `MQTT_PORT` | `1883` | Broker port |
| `MQTT_USER` | | MQTT username (omit for anonymous) |
| `MQTT_PASS` | | MQTT password (omit for anonymous) |
| `VIBRATION_STOP_TIMEOUT_MS` | `180000` | Silence duration before cycle is considered done (ms) |
| `VIBRATION_START_COUNT` | `5` | Vibration pulses required to start a cycle |

## License

MIT
