#include "AuthenticatedProvisioning.h"
#include "BLEManager.h"
#include "ProvisioningOrchestrator.h"
#include "StateManager.h"
#include <cassert>
#include <iostream>

using namespace WiBLE;

namespace {
int connections = 0;
bool connectOK = false;
String notification;
}

BLEManager::BLEManager() {}
BLEManager::~BLEManager() {}
void BLEManager::onDataReceived(BLEDataReceivedCallback callback) { dataReceivedCallback = callback; }
void BLEManager::stopAdvertising() {}
bool BLEManager::notify(const String&, const std::vector<uint8_t>& bytes) {
    notification = String(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    return true;
}
WiFiManager::WiFiManager() {}
WiFiManager::~WiFiManager() {}
ConnectionResult WiFiManager::connect(const String& ssid, const String& password, WiFiSecurityType) {
    assert(ssid == "bench" && password == "");
    ++connections;
    ConnectionResult result;
    result.success = connectOK;
    return result;
}

int main() {
    assert(!startAuthenticatedProvisioning()); // Host builds lack the Security 2 backend.
    StateManager state;
    BLEManager ble;
    WiFiManager wifi;
    state.initialize();
    ProvisioningOrchestrator flow(&state, &ble, &wifi, nullptr);
    const String json = R"({"ssid":"bench","pass":""})";
    const std::vector<uint8_t> credentials(json.begin(), json.end());
    assert(state.handleEvent(StateEvent::START_ADVERTISING));
    assert(state.handleEvent(StateEvent::BLE_CLIENT_CONNECTED));
    for (auto mode : {SecurityLevel::BASIC, SecurityLevel::SECURE, SecurityLevel::ENTERPRISE}) {
        flow.initialize(mode);
        flow.processBLEData(WIBLE_CRED_CHARACTERISTIC, credentials);
        assert(connections == 0 && notification.find("unavailable") != String::npos);
    }
    flow.initialize(SecurityLevel::NONE);
    flow.processBLEData(WIBLE_CRED_CHARACTERISTIC, std::vector<uint8_t>(513, 'x'));
    auto nul = credentials;
    nul.insert(nul.begin() + 1, 0);
    flow.processBLEData(WIBLE_CRED_CHARACTERISTIC, nul);
    assert(connections == 0);
    flow.processBLEData(WIBLE_CRED_CHARACTERISTIC, credentials);
    assert(connections == 1 && state.getCurrentState() == ProvisioningState::BLE_CONNECTED);
    assert(state.handleEvent(StateEvent::BLE_CLIENT_DISCONNECTED));
    assert(state.handleEvent(StateEvent::BLE_CLIENT_CONNECTED));
    connectOK = true;
    flow.processBLEData(WIBLE_CRED_CHARACTERISTIC, credentials);
    assert(connections == 2 && state.getCurrentState() == ProvisioningState::PROVISIONED);
    assert(notification.find("SUCCESS") != String::npos);
    flow.processBLEData(WIBLE_CRED_CHARACTERISTIC, credentials);
    assert(connections == 2);
    state.reset();
    flow.processBLEData(WIBLE_CRED_CHARACTERISTIC, credentials);
    assert(connections == 2);
    std::cout << "PASS: explicit bench mode, bounded writes, WiFi failure, reconnect and reset state\n";
}
