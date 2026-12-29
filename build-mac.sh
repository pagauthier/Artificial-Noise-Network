#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ "$(uname -s)" != Darwin ]]; then echo 'Run this script on macOS.' >&2; exit 1; fi
if [[ "$PWD" == *' '* ]]; then echo 'Move the source to a path without spaces, such as ~/Developer/ANN-Rack.' >&2; exit 1; fi
if [[ "$(sysctl -in sysctl.proc_translated 2>/dev/null || true)" == 1 ]]; then echo 'Use native Apple Silicon Terminal without Rosetta.' >&2; exit 1; fi
if ! xcrun --find clang++ >/dev/null 2>&1; then echo 'Install Apple tools with xcode-select --install'; exit 1; fi
for task_tool in make curl unzip jq zstd; do
 if ! command -v "$task_tool" >/dev/null; then echo "Missing $task_tool. For jq and zstd run brew install jq zstd"; exit 1; fi
done
case "$(uname -m)" in arm64) task_arch=arm64;; x86_64) task_arch=x64;; *) echo 'Unsupported architecture.'; exit 1;; esac
# Choose the SDK matching the architecture of Rack itself. Native Terminal is required.
if [[ -z "${RACK_DIR:-}" ]]; then
 task_sdk="$PWD/.sdk/mac-$task_arch/Rack-SDK"
 if [[ ! -f "$task_sdk/plugin.mk" ]]; then
  mkdir -p "$PWD/.sdk/mac-$task_arch"
  task_tmp="$(mktemp -d)"
  trap 'rm -rf "$task_tmp"' EXIT
  curl --fail --location --retry 2 'https://vcvrack.com/downloads/Rack-SDK-2.6.6-mac-'"$task_arch"'.zip' -o "$task_tmp/sdk.zip"
  unzip -q "$task_tmp/sdk.zip" -d "$PWD/.sdk/mac-$task_arch"
 fi
 export RACK_DIR="$task_sdk"
fi
if [[ ! -f "$RACK_DIR/plugin.mk" ]]; then echo 'RACK_DIR must point to the extracted Rack-SDK directory.'; exit 1; fi
if [[ "$RACK_DIR" == *' '* ]]; then echo 'The SDK path must contain no spaces.'; exit 1; fi
make clean
make -j"$(sysctl -n hw.logicalcpu)" RACK_DIR="$RACK_DIR" CC=clang CXX=clang++
case "${1:-install}" in
 build) make dist RACK_DIR="$RACK_DIR" CC=clang CXX=clang++;;
 install) make install RACK_DIR="$RACK_DIR" CC=clang CXX=clang++;;
 *) echo 'Run bash build-mac.sh [build|install]'; exit 1;;
esac
echo "Built mac-$task_arch. Restart Rack after installation."
