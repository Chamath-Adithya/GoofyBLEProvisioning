# Changelog

## 1.3.0-bench.1

- Check real DHT22 values and the default indicator status in the isolated BLE bench harness.

- Keep motor output opt-in and drive the indicator LOW on BLE disconnect.
- Resume advertising when the central disconnects and check live Wi-Fi status in the application loop.
- Bound BLE writes and reject credential strings containing embedded NUL bytes.
- Add host regressions for EEPROM write and commit failures, notifications and motor defaults.
