#pragma once
#include <Arduino.h>
#include <atomic>
#include <BLECharacteristic.h>
#include <BLEServer.h>

// Inherit from BLECharacteristicCallbacks to handle writes
class ProvisioningManager : public BLECharacteristicCallbacks, private BLEServerCallbacks {
public:
    void init(bool enableMotorControl);
    void update();
    void sendBLE(const String& message);
    bool isMotorOn();

    // BLE callback
    void onWrite(BLECharacteristic* pCharacteristic) override;

private:
    void onDisconnect(BLEServer* disconnectedServer) override;
    void connectWiFi();
    void startBLEProvisioning();
    bool saveWiFiCredentials(const String& ssid, const String& pass);
    void handleMotorCommand(const String& jsonStr);

    bool storageReady = false;
    bool motorControlEnabled = false;
    bool bleProvisioningActive = false;
    std::atomic<bool> motorState{false};


    BLEServer* server = nullptr;
    BLECharacteristic* wifiChar = nullptr;
    BLECharacteristic* sensorChar = nullptr;
    BLECharacteristic* controlChar = nullptr;
};
