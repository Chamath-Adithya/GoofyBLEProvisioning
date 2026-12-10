# GoofyBLEProvisioning

An ESP32 Arduino bench library for receiving Wi-Fi setup data over BLE, reusing credentials after a restart, and sending BLE sensor notifications. The included example samples a DHT22 every five seconds.

## What you can verify

Hosted CI runs host regressions and compiles the DHT22 sketch for ESP32 and
ESP32-C6. BLE writes, Wi-Fi association, reboot recovery and real sensor
notifications still need a physical bench run. See the [changelog](CHANGELOG.md)
for the unreleased changes and the [bench procedure](tests/hardware/README.md)
for the test sequence.

## Install and run

Install the ESP32 Arduino core, ArduinoJson, DHT sensor library, and Adafruit Unified Sensor. Install a ZIP of this checkout with Arduino IDE's **Add .ZIP Library** command. Open **File → Examples → GoofyBLEProvisioning → BLEWiFiProvisioning**.

Wire DHT22 VCC to 3.3 V, GND to GND, and DATA to GPIO 27 on ESP32 Dev Module or GPIO 4 on ESP32-C6 Dev Module. Use a 4.7–10 kΩ pull-up from DATA to 3.3 V if the sensor module does not provide one. Leave actuator wiring disconnected.

Use one long-lived `GoofyBLEProvisioning` object. Call `begin()` once from `setup()`, then call `loop()` regularly. `sendBLE(message)` submits a notification when a client is connected. Keep messages at or below the central's negotiated ATT payload limit. `isMotorOn()` reports the commanded GPIO state.

## BLE behavior

The service starts if Wi-Fi is unavailable. Once started, it remains active until reboot, and advertises again on disconnect. A boot with a successful stored Wi-Fi connection initially leaves BLE off.

| Characteristic UUID | Purpose |
| --- | --- |
| `abcdef01-1234-5678-1234-56789abcdef0` | Write `{"ssid":"bench","pass":"disposable-password"}` with a response. A successful commit restarts the board. |
| `abcdef02-1234-5678-1234-56789abcdef0` | Subscribe to sensor notifications. |
| `abcdef03-1234-5678-1234-56789abcdef0` | Optional indicator control. `begin(true)` enables `{"motor":"ON"}` and `{"motor":"OFF"}`. Disconnect sets GPIO 5 LOW. |

The EEPROM layout supports a 1–31 byte SSID and a password of up to 64 bytes. Use an empty password for an open bench AP. BLE writes are unauthenticated and credentials are stored without application-level encryption. Use an isolated AP, disposable credentials, and a current-limited LED or logic probe for control testing. The default `begin()` leaves GPIO 5 untouched. Keep physical motors disconnected.

See the [bench instructions](tests/hardware/README.md), [contribution guide](CONTRIBUTING.md), and [MIT license](LICENSE).
