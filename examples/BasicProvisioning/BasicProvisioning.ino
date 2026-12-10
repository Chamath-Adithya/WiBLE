// Plaintext provisioning demonstration for an isolated bench with disposable credentials.
#include <WiBLE.h>

WiBLE::WiBLE provisioner;

void setup() {
    Serial.begin(115200);
    WiBLE::ProvisioningConfig config;
    config.deviceName = "WiBLE_ESP32";
    config.securityLevel = WiBLE::SecurityLevel::NONE;
    config.enableBonding = false;
    config.persistCredentials = true;
    if (!provisioner.begin(config)) {
        Serial.println("WiBLE initialization failed");
        return;
    }

    const auto stored = provisioner.getStoredCredentials();
    if (stored.isValid() && provisioner.provisionManually(stored).success) {
        Serial.println("WiFi connected using stored credentials");
    } else if (provisioner.startProvisioning()) {
        Serial.println("Plaintext bench provisioning ready");
    }
}

void loop() {
    provisioner.loop();
    if (Serial.read() == 'R') {
        provisioner.clearProvisioning();
        ESP.restart();
    }
    delay(10);
}
