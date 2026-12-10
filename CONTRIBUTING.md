# Contributing

Report the board, firmware commit, Arduino core or PlatformIO platform version, dependency versions, and steps to reproduce. Use disposable credentials and omit credential values and identifying BLE captures. For changes to provisioning or output control, run the host regression check and describe any physical observations separately.

Run `bash tests/run.sh /path/to/ArduinoJson/src` from the repository. For BLE and output checks, follow [the bench procedure](tests/hardware/README.md) with a non-actuating indicator.

With PlatformIO Core 6.1.19, run `pio run -e esp32` to compile the DHT example on the ESP32 Dev Module. The pinned Espressif32 6.12.0 Arduino framework does not support the ESP32-C6 board target. Compile the C6 example using Arduino ESP32 3.3.10 with the `esp32:esp32:esp32c6:PartitionScheme=huge_app` board selection.
