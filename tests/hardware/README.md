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

## Future authenticated fixture

The host runner provides per-case timeouts, thresholds, failure reporting and a redacted JSON report. An executable fixture adapter must drive the flashed firmware, BLE client and access point. The current review branch has no complete authenticated client handshake . Keep those runs blocked until the firmware and physical fixtures are available.

```sh
python3 tests/hardware/run.py --board esp32 --port /dev/ttyUSB0 --adapter ./local-fixture --firmware-sha "$(git rev-parse HEAD)" --output /tmp/wible-esp32.json
```

The adapter receives `--board`, `--port`, `--case` and `--cycles`. It returns one JSON object on stdout with `status: "observed"` and the corresponding fields below, or `status: "blocked"` when a prerequisite is missing. Exit nonzero for an execution error. Report boolean fields only when directly observed. The runner retains numeric and boolean observations only.

| Case | Required observations from the isolated fixture |
| --- | --- |
| `authenticate` | `authenticated`, `wifi_connected`. Establish a session with the designated test client and observe Wi-Fi association. |
| `credential_security` | `plaintext_rejected`, `secret_absent_from_logs`, `secret_absent_from_capture`. Check the no-session behavior and use synthetic credentials to review UART and bench BLE captures. |
| `failure_recovery` | `invalid_rejected`, `timed_out`, `reconnected`. Check bad input, unavailable AP and successful fresh connection after restoring it. |
| `replay` | `replayed_write_rejected`, `fresh_write_accepted`. Use the fixture client's own previously accepted test message and confirm the new valid session can still provision. |
| `memory` | `completed_cycles`, `heap_loss_bytes`. Compare free heap after warmup and after repeated disconnect and reconnect cycles under identical idle conditions. |
| `performance` | `samples`, `latency_p95_ms`. Measure from authenticated credential submission to Wi-Fi association. Report failed attempts separately. |

Defaults are provisional bench thresholds of 30 cycles, 4 KiB heap loss, and 15 seconds p95. Establish board-specific limits before release. Runs without a fixture adapter produce a blocked report and exit nonzero. Keep raw packets, serial transcripts and bench secrets local.

See the [authenticated fixture requirements](authenticated-fixture.md) for the separate secure provisioning release gate.
