/*
 * Secure provisioning bench example for ESP32.
 * The firmware rejects credential writes without an established secure session.
 * Peer authentication and session establishment still require integration work.
 *
 * Author: Chamath Adithya (SOLVEO)
 */

#include <WiBLE.h>

WiBLE::WiBLE provisioner;

void setup() {
    Serial.begin(115200);

    WiBLE::ProvisioningConfig config;
    config.deviceName = "WiBLE-Secure";
    config.securityLevel = WiBLE::SecurityLevel::SECURE;

    if (!provisioner.begin(config)) {
        Serial.println("Failed to initialize WiBLE");
        return;
    }

    if (!provisioner.startProvisioning()) {
        Serial.println("Failed to start provisioning");
    }
}

void loop() {
    provisioner.loop();
}
