"""Run hardware test cases via a fixture adapter and produce a redacted JSON report."""
import argparse
import json
import math
import subprocess
from pathlib import Path

CASES = {
    "authenticate": ("authenticated", "wifi_connected"),
    "credential_security": ("plaintext_rejected", "secret_absent_from_logs", "secret_absent_from_capture"),
    "failure_recovery": ("invalid_rejected", "timed_out", "reconnected"),
    "replay": ("replayed_write_rejected", "fresh_write_accepted"),
    "memory": ("completed_cycles", "heap_loss_bytes"),
    "performance": ("samples", "latency_p95_ms"),
}


def qualifies(case, sample, args):
    if case == "memory":
        cycles = sample.get("completed_cycles")
        loss = sample.get("heap_loss_bytes")
        return type(cycles) is int and cycles >= args.cycles and type(loss) is int and 0 <= loss <= args.max_heap_loss
    if case == "performance":
        samples = sample.get("samples")
        latency = sample.get("latency_p95_ms")
        return (
            type(samples) is int and samples >= args.cycles
            and type(latency) in (float, int) and math.isfinite(latency)
            and 0 < latency <= args.max_p95_ms
        )
    return all(sample.get(field) is True for field in CASES[case])


def run_case(case, args):
    if not args.adapter:
        return {"status": "blocked", "reason": "fixture adapter missing"}
    fixture_args = [args.adapter, "--board", args.board, "--port", args.port,
                    "--case", case, "--cycles", str(args.cycles)]
    try:
        result = subprocess.run(fixture_args, capture_output=True, text=True, timeout=args.timeout)
        sample = json.loads(result.stdout)
    except (OSError, ValueError, subprocess.TimeoutExpired):
        return {"status": "failed", "reason": "fixture execution or result format"}
    if result.returncode or not isinstance(sample, dict):
        return {"status": "failed", "reason": "fixture execution or result format"}
    if sample.get("status") == "blocked":
        return {"status": "blocked", "reason": "fixture reported missing prerequisite"}
    passed = sample.get("status") == "observed" and qualifies(case, sample, args)
    metrics = {key: sample[key] for key in CASES[case] if type(sample.get(key)) in (bool, int, float)
               and math.isfinite(sample[key])}
    return {"status": "passed" if passed else "failed", "observations": metrics}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--board", choices=("esp32", "esp32-c6"), required=True)
    parser.add_argument("--port", default="")
    parser.add_argument("--adapter", help="Executable fixture driver")
    parser.add_argument("--firmware-sha", required=True)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--cycles", type=int, default=30)
    parser.add_argument("--max-heap-loss", type=int, default=4096)
    parser.add_argument("--max-p95-ms", type=int, default=15000)
    parser.add_argument("--timeout", type=int, default=600, help="Seconds per case")
    args = parser.parse_args()
    if args.adapter and not args.port:
        parser.error("--adapter requires --port")
    if min(args.cycles, args.max_p95_ms, args.timeout) < 1 or args.max_heap_loss < 0:
        parser.error("thresholds must be positive and heap loss must be nonnegative")
    report = {
        "board": args.board,
        "firmware_sha": args.firmware_sha,
        "thresholds": {"cycles": args.cycles, "heap_loss_bytes": args.max_heap_loss, "p95_ms": args.max_p95_ms},
        "cases": {case: run_case(case, args) for case in CASES},
    }
    args.output.write_text(json.dumps(report, indent=2, allow_nan=False) + "\n")
    return int(any(row["status"] != "passed" for row in report["cases"].values()))


if __name__ == "__main__":
    raise SystemExit(main())
