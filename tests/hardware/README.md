# ESP32 bench verification

Status for Phase 2: compiled only. Every step below requires an ESP32, a BLE client, disposable access point credentials and a safe indicator load. Use an isolated bench. The provisioning characteristic accepts plaintext and has no peer authentication.

1. Flash the DHT example on a board with empty credential storage. Start with the motor disconnected. Keep the board off any trusted network.
2. Install Bleak in a test virtual environment and run `python tests/hardware/verify_ble.py BOARD_ADDRESS`. The runner checks service discovery, motor characteristic absence, one parsed sensor notification per session, and reconnection after disconnect. Record board, firmware SHA and host BLE stack.
3. For the separate opt-in build, set `provisioner.begin(true)` in a temporary test sketch. Repeat the runner with `--expect-control`. Check initial pin state and ON/OFF behavior using a current-limited LED or logic probe. Verify an invalid command leaves the pin unchanged. Restore the disabled build afterward.
4. On blank storage, submit valid credentials for the isolated AP with a BLE test client. Expect one restart and confirm Wi-Fi association using the AP client list. Disconnect power, reconnect power, and confirm association again without a credential write. Repeat for an open test AP with an explicit empty password.
5. Disable the AP and reboot. Verify advertising resumes after the Wi-Fi timeout. Verify malformed JSON, missing fields and a 32-byte SSID leave the old record intact and cause no restart. Re-enable the AP and power-cycle to confirm the original record still works.
6. Record the expected provisioning-only BLE behavior: after successful Wi-Fi boot, the BLE service is absent. Continuous sensor reporting after provisioning would require a service lifecycle change.

Keep raw credentials out of logs, screenshots, issues and pull requests. Record PASS, FAIL or BLOCKED for each step.
