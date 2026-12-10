#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
g++ -std=c++17 -O2 -I tests/mocks -I src -I "${1:?Pass the ArduinoJson src directory}" \
    tests/bench.cpp src/GoofyBLEProvisioning.cpp src/core/ProvisioningManager.cpp -o "$build/bench"
"$build/bench"
