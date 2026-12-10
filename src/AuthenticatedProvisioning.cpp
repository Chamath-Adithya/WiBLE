#include "AuthenticatedProvisioning.h"

#if __has_include(<network_provisioning/manager.h>) && __has_include(<network_provisioning/scheme_ble.h>)
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <network_provisioning/manager.h>
#include <network_provisioning/scheme_ble.h>
#endif

#if defined(CONFIG_ESP_PROTOCOMM_SUPPORT_SECURITY_VERSION_2) && CONFIG_ESP_PROTOCOMM_SUPPORT_SECURITY_VERSION_2
namespace {
// Per-device SRP salt and verifier installed by the operator before first boot.
char salt[16];
char verifier[384];
network_prov_security2_params_t credentials{};
char serviceName[24];

void provisioningEvent(void*, network_prov_cb_event_t event, void*) {
    if (event == NETWORK_PROV_WIFI_CRED_FAIL) {
        if (network_prov_mgr_reset_wifi_sm_state_on_failure() != ESP_OK) {
            Serial.println("Provisioning retry unavailable; restart the board.");
        }
    }
}

} // namespace

namespace WiBLE {
bool startAuthenticatedProvisioning() {
    Preferences setup;
    if (!setup.begin("wible-auth", true)) return false;
    const bool loaded = setup.getBytesLength("salt") == sizeof(salt)
        && setup.getBytesLength("verifier") == sizeof(verifier)
        && setup.getBytes("salt", salt, sizeof(salt)) == sizeof(salt)
        && setup.getBytes("verifier", verifier, sizeof(verifier)) == sizeof(verifier);
    setup.end();
    if (!loaded || !WiFi.STA.begin(false)) return false;

    network_prov_mgr_config_t config{};
    config.scheme = network_prov_scheme_ble;
    config.app_event_handler.event_cb = provisioningEvent;
    if (network_prov_mgr_init(config) != ESP_OK) return false;

    bool provisioned = false;
    if (network_prov_mgr_is_wifi_provisioned(&provisioned) != ESP_OK) {
        network_prov_mgr_deinit();
        return false;
    }
    if (provisioned) {
        network_prov_mgr_deinit();
        WiFi.begin();
        return true;
    }

    credentials.salt = salt;
    credentials.salt_len = sizeof(salt);
    credentials.verifier = verifier;
    credentials.verifier_len = sizeof(verifier);
    snprintf(serviceName, sizeof(serviceName), "WiBLE-%012llX",
             static_cast<unsigned long long>(ESP.getEfuseMac() & 0xffffffffffffULL));
    if (network_prov_mgr_start_provisioning(
            NETWORK_PROV_SECURITY_2, &credentials, serviceName, nullptr) != ESP_OK) {
        network_prov_mgr_deinit();
        return false;
    }
    Serial.println(serviceName);
    return true;
}
} // namespace WiBLE
#else
bool WiBLE::startAuthenticatedProvisioning() { return false; }
#endif
