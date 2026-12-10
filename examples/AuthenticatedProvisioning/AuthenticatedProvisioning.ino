#include <Arduino.h>
#include <AuthenticatedProvisioning.h>

void setup() {
    Serial.begin(115200);
    if (!WiBLE::startAuthenticatedProvisioning()) {
        Serial.println("Authenticated provisioning unavailable.");
    }
}

void loop() {
    delay(100);
}
