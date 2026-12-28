#!/usr/bin/env bash
# Run from a terminal in a graphical Ubuntu session. No sudo in this script.
set -euo pipefail
cd "$(dirname "$0")"
if ! command -v cmake >/dev/null || ! command -v ninja >/dev/null || ! command -v gcc >/dev/null || ! command -v g++ >/dev/null || ! command -v pkg-config >/dev/null || ! pkg-config --exists sdl2; then
    echo "Missing build tools. On Ubuntu run:" >&2
    echo "sudo apt install build-essential cmake ninja-build pkg-config libsdl2-dev" >&2
    exit 1
fi
cmake -S . -B build-sim -G Ninja -DPLATFORM=sim -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build-sim --parallel 3
if [[ "${1:-}" == "--test" ]]; then
    exec ctest --test-dir build-sim --output-on-failure
fi
exec ./build-sim/intercom
