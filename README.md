# WiBLE

WiBLE is an ESP32 Arduino library for exploring how BLE onboarding and Wi-Fi connection state fit together. The [BasicProvisioning example](examples/BasicProvisioning) demonstrates credential submission from a BLE central, Wi-Fi association, and restoring saved credentials on reboot.

## Run the bench example

1. Install Arduino ESP32 and open BasicProvisioning. Select the board and a partition scheme with enough application space, such as Huge APP.
2. Upload, open Serial Monitor at 115200 baud, and scan for the device using a BLE client.
3. On an isolated 2.4 GHz test network, write compact JSON such as `{"ssid":"bench","pass":"disposable-password"}` to characteristic `6e400002-b5a3-f393-e0a9-e50e24dcca9e`. The pass field may be empty for an open bench AP. The preview parser supports simple strings and has limited JSON escaping support.
4. Subscribe to status characteristic `6e400003-b5a3-f393-e0a9-e50e24dcca9e` before writing. Use the AP client list to confirm association. Send uppercase `R` over serial to clear saved settings and restart the bench sketch.

## Security and support

BasicProvisioning explicitly selects `SecurityLevel::NONE`. Any nearby central with access to the device can submit credentials while the bench provisioning flow is open. Use disposable credentials. BASIC, SECURE, and ENTERPRISE refuse BLE credential writes. SecureProvisioning exercises that refusal.

The experimental ECDH and CBC helpers are separate from the provisioning flow. Peer identity, authenticated encryption, freshness and replay handling remain release gates. Settings saved in Preferences depend on the device's flash and NVS protection. Some legacy examples and documents describe planned interfaces and unverified capabilities.

Use `bash tests/run.sh` for the host regression check. See [hardware verification](tests/hardware/README.md) and [contributing](CONTRIBUTING.md). Report vulnerabilities privately as described in [SECURITY.md](SECURITY.md).

WiBLE is distributed under the [MIT license](LICENSE).

The standalone [AuthenticatedProvisioning experiment](examples/AuthenticatedProvisioning/) selects Espressif Security 2 and requires per-device enrollment. Physical validation is pending.
