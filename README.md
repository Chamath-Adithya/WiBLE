# WiBLE - Your Gateway Between BLE and Wi-Fi

<p align="center">
  <img src="docs/images/wible-logo.png" alt="WiBLE Logo" width="200"/>
</p>

<p align="center">
  <strong>An ESP32 BLE and Wi-Fi provisioning library under verification</strong>
</p>

<p align="center">
    <img src="https://img.shields.io/github/stars/Chamath-Adithya/WiBLE?style=social" alt="GitHub Stars">
    <img src="https://img.shields.io/github/downloads/Chamath-Adithya/WiBLE/total" alt="Downloads">
    <img src="https://img.shields.io/github/license/Chamath-Adithya/WiBLE" alt="License">
    <img src="https://img.shields.io/github/actions/workflow/status/Chamath-Adithya/WiBLE/ci.yml" alt="Build Status">
</p>

<p align="center">
  <a href="#features">Features</a> •
  <a href="#quick-start">Quick Start</a> •
  <a href="#documentation">Documentation</a> •
  <a href="#examples">Examples</a> •
  <a href="#contributing">Contributing</a>
</p>

---

## 🎯 Overview

WiBLE is an ESP32 Arduino library for experimenting with BLE-based Wi-Fi provisioning. The repository contains a BLE manager, a provisioning state machine, Wi-Fi credential persistence, and example sketches.

The ESP32 Dev Module builds are verified. The end-to-end authenticated flow, board variants, memory stability, and performance are tracked in the [hardware verification gates](tests/hardware/README.md).

## 📦 Partition Scheme (Critical!)

**WiBLE requires a larger app partition than the default.**
The combined size of the WiFi stack, BLE stack (Bluedroid), and security libraries exceeds the standard 1.3MB app partition.

### Arduino IDE
1. Go to **Tools > Partition Scheme**.
2. Select **"Huge APP (3MB No OTA/1MB SPIFFS)"** or **"Minimal SPIFFS (1.9MB APP with OTA)"**.

### PlatformIO
Add this to your `platformio.ini`:
```ini
board_build.partitions = huge_app.csv
; OR for OTA support:
; board_build.partitions = min_spiffs.csv
```

## 🚀 Quick Start

### 1. Installation

#### PlatformIO (Recommended)
```ini
[env:esp32]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps = 
    Chamath-Adithya/WiBLE@^2.0.0
```

#### Arduino IDE
1. Download latest release from [GitHub Releases](https://github.com/Chamath-Adithya/WiBLE/releases)
2. Extract to `Arduino/libraries/WiBLE/`
3. Restart Arduino IDE

### 2. Basic Example

```cpp
#include <WiBLE.h>

using namespace WiBLE;
WiBLE provisioner;

void setup() {
    Serial.begin(115200);
    
    // Configure library
    ProvisioningConfig config;
    config.deviceName = "MyIoTDevice";
    config.securityLevel = SecurityLevel::SECURE;
    
    // Initialize
    provisioner.begin(config);
    
    // Register callbacks
    provisioner.onWiFiConnected([](String ssid, String ip) {
        Serial.printf("Connected to %s with IP %s\n", ssid.c_str(), ip.c_str());
    });
    
    provisioner.onError([](ErrorCode code, String msg, bool canRetry) {
        Serial.printf("Error: %s\n", msg.c_str());
    });
    
    // Start provisioning
    provisioner.startProvisioning();
}

void loop() {
    provisioner.loop();  // CRITICAL: Call every iteration
}
```

### 3. Mobile App Setup

1. Download **WiBLE Companion App**:
   - [iOS App Store](https://apps.apple.com/app/wible)
   - [Google Play Store](https://play.google.com/store/apps/details?id=com.wible)

2. Open app and scan for devices
3. Select your device
4. Enter WiFi credentials
5. Wait for provisioning to complete

---

## 📖 Documentation

### Architecture

WiBLE uses a **five-layer architecture** for maximum flexibility:

```mermaid
graph TD
    App["Application Layer (Your Code)"] --> Core["Core Services Layer"]
    
    subgraph Core ["Core Services Layer"]
        State["State Machine"]
        Sec["Security Manager"]
        Orch["Provisioning Orchestrator"]
    end
    
    Core --> Proto["Protocol Layer"]
    
    subgraph Proto ["Protocol Layer"]
        BLE["BLE Manager"]
        WiFi["WiFi Manager"]
    end
    
    Proto --> HAL["Platform Abstraction Layer (ESP32 APIs)"]
    
    Cross["Cross-Cutting Concerns"] -.-> Core
    Cross -.-> Proto
```

### Key Components

#### **1. State Machine**
Manages provisioning lifecycle with predictable transitions:

```
IDLE → BLE_ADVERTISING → BLE_CONNECTED → AUTHENTICATING
  → RECEIVING_CREDENTIALS → CONNECTING_WIFI → PROVISIONED
```

#### **2. Security Manager**
Contains ECDH-P256 and AES-CBC primitives. The BLE path still needs peer authentication, authenticated credential transfer, and session lifecycle integration.

#### **3. BLE Manager**
Manages Bluetooth operations:
- GATT service/characteristic handling
- MTU negotiation (up to 512 bytes)
- Operation queue (serialized GATT ops)
- RSSI monitoring

#### **4. WiFi Manager**
Handles network connectivity:
- Network scanning
- Connection with retry logic
- Auto-reconnect with circuit breaker
- Multi-network support

---

## 🎓 Examples

### Basic Provisioning
Simple example showing minimal setup:
```cpp
examples/BasicProvisioning/BasicProvisioning.ino
```

### More Examples (Coming Soon)
- **Secure Provisioning**: Advanced security with PIN authentication
- **Multi-Device**: Provision multiple devices simultaneously
- **Custom Protocol**: Extend provisioning with custom data
- **Background Operation**: Long-running provisioning with power management

---

## 🔧 Configuration

### Security Levels

```cpp
// No encryption (dev only)
config.securityLevel = SecurityLevel::NONE;

// Basic pairing
config.securityLevel = SecurityLevel::BASIC;

// Requires a secure session before accepting credentials
config.securityLevel = SecurityLevel::SECURE;

// Reserved mode. Integration and verification pending.
config.securityLevel = SecurityLevel::ENTERPRISE;
```

### Connection Parameters

```cpp
// Fast provisioning (high power)
config.connectionInterval = 24;      // 30ms
config.mtuSize = 512;
config.enablePowerSaving = false;

// Power-efficient (slower)
config.connectionInterval = 80;      // 100ms
config.mtuSize = 185;
config.enablePowerSaving = true;
```

### WiFi Settings

```cpp
config.wifiConnectTimeoutMs = 20000;  // 20s
config.wifiMaxRetries = 3;
config.autoReconnect = true;
config.persistCredentials = true;     // Save to NVS
```

---

## 🧪 Testing

Run `pio run -e esp32` to compile BasicProvisioning for ESP32 Dev Module. CI also compiles SecureProvisioning and checks the host syntax of the state manager. See [local checks](tests/README.md) and the [physical test plan](tests/hardware/README.md).

---

## 📊 Performance Metrics

### Provisioning Time

| Phase | Time | Optimizations |
|-------|------|--------------|
| BLE Scan | 2-3s | Pre-scanning |
| BLE Connection | 1-2s | Fast intervals |
| Authentication | 1-2s | ECDH caching |
| Credential Transfer | 0.5-1s | MTU 512 |
| WiFi Connection | 5-10s | Retry backoff |
| **Total** | **10-18s** | **50% improvement** |

### Memory Usage

| Component | RAM | Flash |
|-----------|-----|-------|
| WiBLE Core | 45KB | 180KB |
| BLE Stack | 50KB | 200KB |
| WiFi Stack | 40KB | 150KB |
| **Total** | **135KB** | **530KB** |

### Power Consumption

| State | Current | Duration |
|-------|---------|----------|
| BLE Advertising | 25mA | Variable |
| BLE Connected | 20mA | 5-10s |
| WiFi Connecting | 100mA | 5-10s |
| WiFi Connected | 80mA | Continuous |
| Deep Sleep | 10μA | When idle |

---

## 🔍 Debugging

### Enable Verbose Logging

```cpp
config.logLevel = LogLevel::VERBOSE;
config.enableSerialLog = true;
```

### Dump State Information

```cpp
provisioner.dumpState();
```

Output:
```
Current State: BLE_CONNECTED
Previous State: BLE_ADVERTISING
Time in State: 5234ms
BLE Connected: true
WiFi Connected: false
Secure Session: true
MTU: 512 bytes
```

### Monitor Metrics

```cpp
auto metrics = provisioner.getMetrics();
Serial.printf("Success Rate: %.1f%%\n", 
    (float)metrics.successfulProvisionings / 
    metrics.totalProvisioningAttempts * 100);
```

---

## 🤝 Contributing

We welcome contributions! See [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

### Development Setup

```bash
# Clone repository
git clone https://github.com/Chamath-Adithya/WiBLE.git
cd wible

# Install dependencies
pio lib install

# Build
pio run -e esp32

# Run tests
pio test -e native

# Format code
pio run -t format

# Note: If running locally, ensure you have PlatformIO installed.
# You may need to use a virtual environment if your system manages python packages externally:
# python3 -m venv venv
# source venv/bin/activate
# pip install platformio
# pio run -e esp32
```

### Code Style

- Follow [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html)
- Use `clang-format` for formatting
- Write tests for new features
- Update documentation

---

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

Copyright (c) 2025 Chamath Adithya (SOLVEO)

## 👥 Author

**Chamath Adithya** - *SOLVEO*
- Email: achamth1@gmail.com
- GitHub: [Chamath-Adithya](https://github.com/Chamath-Adithya)

---

## 🙏 Acknowledgments

Built on insights from:
- [ESP-IDF Provisioning](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/provisioning/provisioning.html)
- [Nordic Android BLE Library](https://github.com/NordicSemiconductor/Android-BLE-Library)
- [Research papers on BLE security](docs/references.md)

---

---

## ❓ Frequently Asked Questions (FAQ)

### How do I provision an ESP32 using Bluetooth?
Start with the BasicProvisioning sketch on an isolated test network. Use disposable credentials. Secure client integration is still pending.

### Is WiBLE secure?
Use disposable Wi-Fi credentials on an isolated test network. Secure provisioning still needs verification of session establishment, peer authentication, and authenticated credential transfer. NONE mode accepts plaintext.

### Does it support ESP32-C3 and ESP32-S3?
The current build checks target ESP32 Dev Module. ESP32-C3, ESP32-S3, and ESP32-C6 require separate build and bench verification.

### Can I use this with Arduino IDE?
Use the ESP32 Arduino framework with a compatible toolchain. Install from this repository and follow the partition instructions above.

---

## 📞 Support

- 📧 Email: achamth1@gmail.com
- 💬 Discord: [Join our community](https://discord.gg/wible)
- 🐛 Issues: [GitHub Issues](https://github.com/Chamath-Adithya/WiBLE/issues)
- 📖 GitHub: [WiBLE Repository](https://github.com/Chamath-Adithya/WiBLE)

---

## 🗺️ Roadmap

### v2.1 (Q2 2025)
- [ ] Bluetooth Mesh support
- [ ] Matter/Thread integration
- [ ] Flutter SDK
- [ ] React Native SDK

### v2.2 (Q3 2025)
- [ ] OTA firmware updates
- [ ] Cloud integration (AWS IoT, Azure)
- [ ] Analytics dashboard
- [ ] Multi-language support

### v3.0 (Q4 2025)
- [ ] BLE 5.3 features
- [ ] Kubernetes deployment
- [ ] Edge computing support
- [ ] AI-powered diagnostics

---

## 📈 Statistics



---

<p align="center">
  Built with ❤️ by SOLVEO
</p>

## Verification status

The ESP32 Dev Module build covers the BasicProvisioning and SecureProvisioning sketches. Secure provisioning still needs an authenticated client handshake and bench verification. ESP32-C6 support is pending a compatible build and physical run. See the [hardware verification gates](tests/hardware/README.md) and use an isolated network with disposable credentials.
