#pragma once
#include <array>
#include <cstring>
#include <map>
#include <string>

using String = std::string;
inline unsigned ticks = 0;
inline unsigned millis() { return ticks; }
inline void delay(unsigned ms) { ticks += ms; }
inline constexpr int OUTPUT = 1, LOW = 0, HIGH = 1, WIFI_STA = 1, WL_CONNECTED = 3;
inline int pinWrites = 0, pinLevel = LOW;
inline void pinMode(int, int) {}
inline void digitalWrite(int, int level) { ++pinWrites; pinLevel = level; }
struct FakeSerial { void println(const String&) {} }; inline FakeSerial Serial;
struct FakeESP { int restarts = 0; void restart() { ++restarts; } }; inline FakeESP ESP;
struct FakeWiFi {
    int connection = 0;
    int status() { return connection; }
    void persistent(bool) {}
    void mode(int) {}
    void begin(const char*, const char*) {}
}; inline FakeWiFi WiFi;
struct FakeEEPROM {
    bool ready = true, commitOK = false, shortWrite = false;
    int commits = 0;
    std::array<char, 128> pending{}, stored{};
    bool begin(int) { return ready; }
    String readString(int offset) { return stored.data() + offset; }
    size_t writeBytes(int offset, const void* bytes, size_t size) {
        if (shortWrite) return 0;
        std::memcpy(pending.data() + offset, bytes, size);
        return size;
    }
    bool commit() {
        ++commits;
        if (!commitOK) return false;
        stored = pending;
        return true;
    }
}; inline FakeEEPROM EEPROM;

class BLECharacteristic;
class BLEServer;
struct BLECharacteristicCallbacks { virtual void onWrite(BLECharacteristic*) = 0; };
struct BLEServerCallbacks { virtual void onDisconnect(BLEServer*) = 0; };
struct BLECharacteristic {
    enum { PROPERTY_WRITE, PROPERTY_NOTIFY };
    BLECharacteristicCallbacks* callback = nullptr;
    String value;
    int notifications = 0;
    void setCallbacks(BLECharacteristicCallbacks* cb) { callback = cb; }
    String getValue() { return value; }
    void setValue(const char* bytes) { value = bytes; }
    void notify() { ++notifications; }
    void write(const String& bytes) { value = bytes; callback->onWrite(this); }
};
struct BLEService {
    std::map<String, BLECharacteristic> characteristics;
    BLECharacteristic* createCharacteristic(const char* uuid, int) { return &characteristics[uuid]; }
    void start() {}
};
struct BLEAdvertising {
    int starts = 0;
    void addServiceUUID(const char*) {}
    void start() { ++starts; }
};
struct BLEServer {
    BLEService service;
    BLEAdvertising advertising;
    BLEServerCallbacks* callback = nullptr;
    int connections = 0;
    void setCallbacks(BLEServerCallbacks* cb) { callback = cb; }
    BLEService* createService(const char*) { return &service; }
    BLEAdvertising* getAdvertising() { return &advertising; }
    void startAdvertising() { advertising.start(); }
    int getConnectedCount() { return connections; }
};
struct BLEDevice {
    inline static BLEServer server;
    static void init(const char*) {}
    static void setMTU(int) {}
    static BLEServer* createServer() { return &server; }
};
