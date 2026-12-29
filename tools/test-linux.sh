#!/bin/bash
# Reproduce SDK verification on Linux. Run from the project root with RACK_DIR set.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${RACK_DIR:?Set RACK_DIR to a Linux Rack SDK directory}"
RACK_DIR="$(cd "$RACK_DIR" && pwd)"
mkdir -p build/tests
c++ -std=c++11 -O2 tests/core_test.cpp -o build/tests/core_test
build/tests/core_test
for task_test in rack svg widget; do
 c++ -std=c++11 -O2 -I"$RACK_DIR/include" -I"$RACK_DIR/dep/include" "tests/${task_test}_test.cpp" -L"$RACK_DIR" -lRack -Wl,-rpath,"$RACK_DIR" -o "build/tests/${task_test}_test"
 "build/tests/${task_test}_test"
done
make -j2 RACK_DIR="$RACK_DIR"
make dist RACK_DIR="$RACK_DIR"
