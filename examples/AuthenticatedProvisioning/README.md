# Authenticated provisioning experiment

This standalone firmware uses the ESP32 Arduino 3.3.10 network provisioning manager over BLE. It selects only Espressif protocomm Security 2 (SRP-6a and AES-GCM). The legacy WiBLE GATT service is absent from this firmware. The WiBLE library API continues to refuse credential writes in its protected modes.

Before first boot, install a per-device SRP salt and verifier through the owner's factory NVS setup. Use Espressif's Security 2 tooling and a unique high-entropy setup password delivered separately to the intended operator. In the default NVS partition, store the 16-byte salt and 384-byte verifier as blobs named `salt` and `verifier` in namespace `wible-auth`. Missing or incorrectly sized enrollment data prevents the BLE service from starting. Keep setup secrets out of source, logs and reusable images. Use a Security 2 capable client with the enrolled username and password.

On a bench board, check successful first provisioning, a reconnect with stored Wi-Fi after reboot, rejection of an unenrolled client and stale session traffic, and a fresh attempt after incorrect AP credentials. To reprovision, the operator must clear only the Wi-Fi provisioning state while preserving device enrollment. The example relies on vendor session handling. The physical BLE transcript, retry behavior, replay checks and secure factory enrollment remain release gates.

[Espressif provisioning API](https://docs.espressif.com/projects/esp-idf/en/v5.2/esp32/api-reference/provisioning/wifi_provisioning.html)

The sketch calls the library entry point `WiBLE::startAuthenticatedProvisioning()`
from `AuthenticatedProvisioning.h`. Call it once from setup before initializing
any other BLE or provisioning service. It owns the Espressif provisioning
manager for the session and uses the station driver's credential store. A core
without Security 2 returns false. This entry point has no legacy BLE fallback.
