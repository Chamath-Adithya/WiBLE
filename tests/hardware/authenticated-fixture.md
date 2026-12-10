# Hardware-in-the-loop release gates

Run once per board, with an ESP32 or ESP32-C6, serial connection, a BLE host, isolated access point and disposable credentials. Record the exact firmware commit, board revision, Arduino core, client version and whether the access point uses an open or protected test network.

The host runner provides per-case timeouts, thresholds, failure reporting and a redacted JSON report. An executable fixture adapter must drive the flashed firmware, BLE client and access point. Flash the AuthenticatedProvisioning sketch to exercise the library entry point, using an Espressif Security 2 client with per-device enrollment. The repository does not ship an adapter that controls the client and access point. Keep the runs blocked until physical fixtures are available.

```sh
python3 tests/hardware/run.py --board esp32 --port /dev/ttyUSB0 --adapter ./local-fixture --firmware-sha "$(git rev-parse HEAD)" --output /tmp/wible-esp32.json
```

The adapter receives `--board`, `--port`, `--case` and `--cycles`. It returns one JSON object on stdout with `status: "observed"` and the corresponding fields below, or `status: "blocked"` when a prerequisite is missing. Exit nonzero for an execution error. Report boolean fields only when directly observed. The runner retains numeric and boolean observations only.

| Case | Required observations from the isolated fixture |
| --- | --- |
| `authenticate` | `authenticated`, `wifi_connected`. First confirm a wrong enrollment password produces no association. Then establish a fresh session with the enrolled test client and observe Wi-Fi association. |
| `credential_security` | `plaintext_rejected`, `secret_absent_from_logs`, `secret_absent_from_capture`. Check the no-session behavior and use synthetic credentials to review UART and bench BLE captures. |
| `failure_recovery` | `invalid_rejected`, `timed_out`, `reconnected`. Check bad input, unavailable AP and successful fresh connection after restoring it. |
| `replay` | `replayed_write_rejected`, `fresh_write_accepted`. Use the fixture client's own previously accepted test message and confirm the new valid session can still provision. |
| `memory` | `completed_cycles`, `heap_loss_bytes`. Compare free heap after warmup and after repeated disconnect and reconnect cycles under identical idle conditions. |
| `performance` | `samples`, `latency_p95_ms`. Measure from authenticated credential submission to Wi-Fi association. Report failed attempts separately. |

Defaults are provisional bench thresholds of 30 cycles, 4 KiB heap loss, and 15 seconds p95. Establish board-specific limits before release. Runs without a fixture adapter produce a blocked report and exit nonzero. Keep raw packets, serial transcripts and bench secrets local.
