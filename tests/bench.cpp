#include "GoofyBLEProvisioning.h"
#include "config/Config.h"
#include <cassert>
#include <chrono>
#include <iostream>

int main() {
    GoofyBLEProvisioning kit;
    WiFi.connection = WL_CONNECTED;
    kit.begin();
    kit.loop();
    auto& server = BLEDevice::server;
    auto& chars = server.service.characteristics;
    assert(chars.empty());
    WiFi.connection = 0;
    kit.loop();
    assert(pinWrites == 0);
    assert(chars.count(CHAR_UUID_CONTROL) == 0);
    auto& credential = chars.at(CHAR_UUID_WIFI);
    auto& sensor = chars.at(CHAR_UUID_SENSOR);
    kit.sendBLE("42");
    assert(sensor.notifications == 0);
    server.connections = 1;
    kit.sendBLE("42");
    assert(sensor.notifications == 1 && sensor.value == "42");

    credential.write(R"({"ssid":1,"pass":""})");
    credential.write(R"({"ssid":"a\u0000b","pass":""})");
    credential.write(R"({"ssid":"12345678901234567890123456789012","pass":""})");
    credential.write(String(513, 'x'));
    assert(EEPROM.commits == 0 && ESP.restarts == 0);
    const auto valid = R"({"ssid":"bench","pass":""})";
    EEPROM.shortWrite = true;
    credential.write(valid);
    assert(EEPROM.commits == 0 && ESP.restarts == 0);
    EEPROM.shortWrite = false;
    credential.write(valid);
    assert(EEPROM.commits == 1 && ESP.restarts == 0 && EEPROM.stored[0] == 0);
    EEPROM.commitOK = true;
    credential.write(valid);
    assert(EEPROM.commits == 2 && ESP.restarts == 1);
    assert(String(EEPROM.stored.data()) == "bench" && EEPROM.stored[32] == 0);

    server = {};
    GoofyBLEProvisioning indicator;
    indicator.begin(true);
    indicator.loop();
    auto& motor = chars.at(CHAR_UUID_CONTROL);
    motor.write(R"({"motor":"ON\u0000"})");
    assert(!indicator.isMotorOn() && pinLevel == LOW);
    motor.write(R"({"motor":"ON"})");
    assert(indicator.isMotorOn() && pinLevel == HIGH);
    server.callback->onDisconnect(&server);
    assert(!indicator.isMotorOn() && pinLevel == LOW && server.advertising.starts == 2);
    constexpr int samples = 10000;
    const auto start = std::chrono::steady_clock::now();
    for (int sample = 0; sample < samples; ++sample) {
        motor.write(R"({"motor":"UNKNOWN"})");
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    assert(!indicator.isMotorOn() && pinLevel == LOW);
    const std::chrono::duration<double, std::micro> microseconds = elapsed;
    std::cout << "Host-only bounded JSON motor input, " << samples << " samples, "
              << microseconds.count() / samples << " us/operation\n";
    std::cout << "PASS: reconnect, notifications, bounded input, write/commit failure, persistence and motor defaults\n";
}
