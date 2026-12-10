#pragma once

namespace WiBLE {
// Call once in setup(), before starting any other BLE or provisioning service.
// Loads device enrollment from NVS and starts Espressif BLE Security 2, or
// reconnects using previously persisted station credentials. Fails closed.
bool startAuthenticatedProvisioning();
}
