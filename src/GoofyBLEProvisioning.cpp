#include "GoofyBLEProvisioning.h"

void GoofyBLEProvisioning::begin(bool enableMotorControl) {
    provisioningManager.init(enableMotorControl);
}

void GoofyBLEProvisioning::loop() {
    provisioningManager.update();
}

void GoofyBLEProvisioning::sendBLE(const String& message) {
    provisioningManager.sendBLE(message);
}

bool GoofyBLEProvisioning::isMotorOn() {
    return provisioningManager.isMotorOn();
}
