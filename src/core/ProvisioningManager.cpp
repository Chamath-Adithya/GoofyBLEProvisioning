#include "ProvisioningManager.h"
#include "../config/Config.h"
#include <WiFi.h>
#include <EEPROM.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <ArduinoJson.h>
#include <BLEServer.h>
#if defined(CONFIG_BT_BLUEDROID_ENABLED)
#include <BLE2902.h>
#endif

void ProvisioningManager::init(bool enableMotorControl) {
    motorControlEnabled = enableMotorControl;
    storageReady = EEPROM.begin(EEPROM_SIZE);
    if (motorControlEnabled) {
        pinMode(MOTOR_PIN, OUTPUT);
        digitalWrite(MOTOR_PIN, LOW);
    }
    if (storageReady) connectWiFi();
}

void ProvisioningManager::update() {
    if (!bleProvisioningActive && WiFi.status() != WL_CONNECTED) {
        startBLEProvisioning();
    }
    // BLE runs in callback, no periodic tasks needed here
}

void ProvisioningManager::connectWiFi() {
    String ssid = EEPROM.readString(0);
    String pass = EEPROM.readString(32);
    if (ssid.length() == 0) return;
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
        delay(100);
    }
}

void ProvisioningManager::startBLEProvisioning() {
    BLEDevice::init("ESP32_BLE_Provisioner");
    BLEDevice::setMTU(247);
    server = BLEDevice::createServer();
    server->setCallbacks(this);
    BLEService* service = server->createService(SERVICE_UUID);

    // WiFi credentials characteristic
    wifiChar = service->createCharacteristic(CHAR_UUID_WIFI, BLECharacteristic::PROPERTY_WRITE);
    wifiChar->setCallbacks(this);

    // Sensor data notification characteristic
    sensorChar = service->createCharacteristic(CHAR_UUID_SENSOR, BLECharacteristic::PROPERTY_NOTIFY);
#if defined(CONFIG_BT_BLUEDROID_ENABLED)
    sensorChar->addDescriptor(new BLE2902());
#endif

    // Motor control characteristic
    if (motorControlEnabled) {
        controlChar = service->createCharacteristic(CHAR_UUID_CONTROL, BLECharacteristic::PROPERTY_WRITE);
        controlChar->setCallbacks(this);
    }

    service->start();
    server->getAdvertising()->addServiceUUID(SERVICE_UUID);
    server->startAdvertising();
    bleProvisioningActive = true;
    Serial.println("📶 BLE Provisioning Mode Started");
}

void ProvisioningManager::onWrite(BLECharacteristic* pCharacteristic) {
    const auto payload = pCharacteristic->getValue();
    if (payload.length() == 0 || payload.length() > 512 ||
        memchr(payload.c_str(), 0, payload.length())) {
        return;
    }
    const String value(payload.c_str());
    if (pCharacteristic == wifiChar) {
        DynamicJsonDocument doc(256);
        auto err = deserializeJson(doc, value);
        if (err || !doc["ssid"].is<const char*>() || !doc["pass"].is<const char*>()) {
            Serial.println("Invalid WiFi credential payload");
            return;
        }
        const JsonString ssidField = doc["ssid"].as<JsonString>();
        const JsonString passField = doc["pass"].as<JsonString>();
        if (memchr(ssidField.c_str(), 0, ssidField.size()) ||
            memchr(passField.c_str(), 0, passField.size())) {
            return;
        }
        const String ssid(ssidField.c_str());
        const String pass(passField.c_str());
        if (!saveWiFiCredentials(ssid, pass)) {
            Serial.println("WiFi credentials could not be stored");
            return;
        }
        Serial.println("WiFi credentials saved, restarting...");
        ESP.restart();
    } else if (motorControlEnabled && pCharacteristic == controlChar) {
        handleMotorCommand(value);
    }
}

bool ProvisioningManager::saveWiFiCredentials(const String& ssid, const String& pass) {
    // Include the terminator before the legacy password offset.
    if (!storageReady || ssid.length() == 0 || ssid.length() >= 32 || pass.length() > 64) {
        return false;
    }
    uint8_t record[EEPROM_SIZE] = {};
    memcpy(record, ssid.c_str(), ssid.length());
    memcpy(record + 32, pass.c_str(), pass.length());
    return EEPROM.writeBytes(0, record, sizeof(record)) == sizeof(record) && EEPROM.commit();
}

void ProvisioningManager::onDisconnect(BLEServer* disconnectedServer) {
    if (motorControlEnabled) {
        digitalWrite(MOTOR_PIN, LOW);
        motorState = false;
    }
    disconnectedServer->getAdvertising()->start();
}

void ProvisioningManager::handleMotorCommand(const String& jsonStr) {
    DynamicJsonDocument doc(128);
    auto err = deserializeJson(doc, jsonStr);
    if (err) {
        Serial.println("❌ Invalid JSON");
        return;
    }
    if (doc["motor"].is<const char*>()) {
        const JsonString cmd = doc["motor"].as<JsonString>();
        if (cmd.size() == 2 && memcmp(cmd.c_str(), "ON", 2) == 0) {
            digitalWrite(MOTOR_PIN, HIGH);
            motorState = true;
            Serial.println("⚙️ Motor ON");
        } else if (cmd.size() == 3 && memcmp(cmd.c_str(), "OFF", 3) == 0) {
            digitalWrite(MOTOR_PIN, LOW);
            motorState = false;
            Serial.println("🛑 Motor OFF");
        }
    }
}

bool ProvisioningManager::isMotorOn() {
    return motorState.load();
}

void ProvisioningManager::sendBLE(const String& message) {
    if (sensorChar && server->getConnectedCount() > 0) {
        sensorChar->setValue(message.c_str());
        sensorChar->notify();
    }
}
