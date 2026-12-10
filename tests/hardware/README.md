# ESP32 bench verification

Status: firmware compile and host tests only until bench observations are recorded. Every step below requires an ESP32, a BLE client, disposable access point credentials and a safe indicator load. Use an isolated bench. The provisioning characteristic accepts plaintext and has no peer authentication.

1. Flash the DHT example on a board with empty credential storage. Use only an LED or logic probe for the optional output. Keep the board off any trusted network.
2. Install Bleak in a test virtual environment and run `python tests/hardware/verify_ble.py BOARD_ADDRESS`. The runner checks service discovery, motor characteristic absence, one finite in-range DHT22 notification and an OFF status per session, and reconnection after disconnect. Record board, firmware SHA and host BLE stack.
3. For the separate opt-in build, set `provisioner.begin(true)` in a temporary test sketch. Repeat the runner with `--expect-control`. Check initial pin state and ON/OFF behavior using a current-limited LED or logic probe. Verify an invalid command leaves the pin unchanged. Restore the disabled build afterward.
4. On blank storage, submit valid credentials for the isolated AP with a BLE test client. Expect one restart and confirm Wi-Fi association using the AP client list. Disconnect power, reconnect power, and confirm association again without a credential write. Repeat for an open test AP with an explicit empty password.
5. Disable the AP and reboot. Verify advertising resumes after the Wi-Fi timeout. Verify malformed JSON, missing fields and a 32-byte SSID leave the old record intact and cause no restart. Re-enable the AP and power-cycle to confirm the original record still works.
6. Record the expected provisioning-only BLE behavior: after successful Wi-Fi boot, the BLE service is absent. Continuous sensor reporting after provisioning would require a service lifecycle change.

Keep raw credentials out of logs, screenshots, issues and pull requests. Record PASS, FAIL or BLOCKED for each step.

Record separate results for ESP32 and ESP32-C6. A harness PASS covers BLE discovery, characteristic visibility, sensor payload, and reconnect. Record AP association, power-cycle persistence, malformed-write recovery, and GPIO observations independently.

Run from the checkout. Connect a USB data cable, identify the spare board using `arduino-cli board list`, then set `board` to `esp32` or `esp32c6` and `port` to the selected serial device.

```sh
arduino-cli compile --fqbn "esp32:esp32:$board:PartitionScheme=huge_app" \
  --library "$PWD" --upload --port "$port" examples/BLEWiFiProvisioning
arduino-cli monitor --port "$port" --config baudrate=115200
python3 -m venv /tmp/goofy-bench
/tmp/goofy-bench/bin/pip install bleak==0.22.3
/tmp/goofy-bench/bin/python tests/hardware/verify_ble.py "$address"
```

Use GPIO 27 (ESP32) or GPIO 4 (ESP32-C6) for DHT22 DATA, 3.3 V for VCC and shared ground. Use a 4.7–10 kΩ pull-up if the module lacks one. In the separate opt-in test use GPIO 5 through 1 kΩ to an LED and ground, or attach a logic probe with common ground. Never connect a motor, relay, or other actuator during this test. Write `{"motor":"ON"}`, then disconnect before sending OFF. The indicator must go LOW before the next central connects. After reboot it must start LOW with opt-in and remain unconfigured in the default build. Observe with a probe if checking startup transitions.

The legacy EEPROM credential slot begins at offset 0 and the password at offset 32. If a clean reset is needed, use a spare board or erase flash only after confirming the selected board may lose all data. Record one redacted UART log, two successful parsed notifications from two connections, AP association before and after power cycle, and output state during reset and disconnect.
