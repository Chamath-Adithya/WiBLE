# WiBLE physical bench checks

Use an ESP32 Dev Module or ESP32-C6 Dev Module, a USB data cable, a BLE-capable host, and an isolated 2.4 GHz AP with disposable credentials. No external GPIO wiring is required. Use a spare board with known empty application settings. Verify board and port with `arduino-cli board list` before uploading. Record the exact firmware commit, board revision, BLE host and core versions.

Run from the WiBLE checkout. Set `board=esp32` or `board=esp32c6`, then set `port` to the owner-selected USB serial port and `address` to the test device address discovered with the local BLE scanner. Swap `sketch` to SecureProvisioning for the refusal check. An upload replaces application firmware.

```sh
fqbn="esp32:esp32:$board:PartitionScheme=huge_app"
sketch=BasicProvisioning
arduino-cli compile --fqbn "$fqbn" --library "$PWD" --upload --port "$port" "examples/$sketch"
arduino-cli monitor --port "$port" --config baudrate=115200
```

In a separate host shell, install the fixture client in a virtual environment.

```sh
python3 -m venv /tmp/wible-bench
/tmp/wible-bench/bin/pip install bleak==0.22.3
/tmp/wible-bench/bin/python tests/hardware/check_ble.py "$address" invalid
/tmp/wible-bench/bin/python tests/hardware/check_ble.py "$address" accept
```

Expect the invalid input to return an error and make no AP association. Expect acceptance to produce SUCCESS and an AP association. Power-cycle and confirm association without a write. Send uppercase R through the serial monitor, then confirm advertising and absence of association until a fresh write. Test reconnect by dropping the BLE link before a valid write, and Wi-Fi failure with the AP disabled during submission. Re-enable the AP and check that another connection can provision. For the SecureProvisioning sketch, run the client with `reject` and expect ERROR with no association. Inspect serial transcripts for disclosure of disposable SSID or password. Keep raw test data local.

Capture the script JSON, redacted UART transcript, AP association timestamps and exact build versions. The script's latency is host write-to-status time. For a board performance report, instrument `millis()` and `ESP.getFreeHeap()` at the same firmware milestones, record 30 cycles after warmup with failures counted, and report median and p95 latency plus heap before and after the series.


See the [authenticated fixture requirements](authenticated-fixture.md) for the separate secure provisioning release gate.
