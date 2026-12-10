#pragma once
#include <Arduino.h>
#include <atomic>
#include <BLECharacteristic.h>
#include <BLEServer.h>

// Inherit from BLECharacteristicCallbacks to handle writes
class ProvisioningManager : public BLECharacteristicCallbacks {
public:
    void init(bool enableMotorControl);
    void update();
    void sendBLE(const String& message);
    bool isMotorOn();

    // BLE callback
    void onWrite(BLECharacteristic* pCharacteristic) override;

private:
    void connectWiFi();
    void startBLEProvisioning();
    bool saveWiFiCredentials(const String& ssid, const String& pass);
    void handleMotorCommand(const String& jsonStr);

    bool storageReady = false;
    bool motorControlEnabled = false;
    bool wifiConnected = false;
    bool bleProvisioningActive = false;
    std::atomic<bool> motorState{false};

    class AdvertisingCallbacks : public BLEServerCallbacks {
        void onDisconnect(BLEServer* server) override { server->startAdvertising(); }
    } advertisingCallbacks;

    BLEServer* server = nullptr;
    BLECharacteristic* wifiChar = nullptr;
    BLECharacteristic* sensorChar = nullptr;
    BLECharacteristic* controlChar = nullptr;
};
