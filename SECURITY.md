# Security policy

WiBLE is an embedded developer preview. BLE credential writes in BASIC, SECURE, and ENTERPRISE are refused. The isolated bench example explicitly enables plaintext writes with NONE. Use a disposable access point and credentials in that example.

Report security findings privately to **achamth1@gmail.com** with the firmware commit, board and toolchain versions, and a redacted description of the behavior. Omit secrets and raw captures containing credentials.
