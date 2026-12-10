#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
g++ -std=c++17 -O2 -I src -I tests/mocks -DARDUINO=100 \
    tests/provisioning.cpp tests/mocks/Arduino.cpp src/StateManager.cpp src/ProvisioningOrchestrator.cpp \
    src/AuthenticatedProvisioning.cpp \
    -o "$build/provisioning"
"$build/provisioning"
