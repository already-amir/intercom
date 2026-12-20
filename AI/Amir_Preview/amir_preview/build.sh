#!/usr/bin/env bash
# Run on Linux. No firmware or SDK files are altered.
SDK="/home/amir/Desktop/luckfox"
OPENCV_DIR="/home/amir/Desktop/luckfox/opencv-mobile-4.10.0-luckfox-pico/lib/cmake/opencv4"
set -euo pipefail
cd "$(dirname "$0")"
case "${1:-all}" in
    lcd|all) ;;
    *) echo "Usage: ./build.sh [lcd|all]" >&2; exit 2 ;;
esac
: "${SDK:?Set SDK to the absolute path of your Luckfox SDK}"
prefix="$SDK/arm-rockchip830-linux-uclibcgnueabihf/bin/arm-rockchip830-linux-uclibcgnueabihf-"
prefix="${CROSS_COMPILE:-$prefix}"
cc="$(command -v "${prefix}gcc" || true)"
if [[ -z "$cc" ]]; then
    echo "Missing ${prefix}gcc. Check SDK or set CROSS_COMPILE to the full toolchain prefix." >&2
    exit 1
fi
mkdir -p build
"$cc" -std=gnu11 -O2 -Wall -Wextra src/lcd_test.c src/lcd.c src/pixels.c -o build/lcd_test -lrt
echo "Built build/lcd_test"
if [[ "${1:-all}" == lcd ]]; then exit 0; fi
cxx="$(command -v "${prefix}g++" || true)"
if [[ -z "$cxx" ]]; then echo "Missing ${prefix}g++" >&2; exit 1; fi
if [[ -z "${OPENCV_DIR:-}" ]]; then
    shopt -s nullglob
    matches=("$PWD"/opencv-mobile-*-luckfox-pico/lib/cmake/opencv4/OpenCVConfig.cmake)
    if [[ ${#matches[@]} -ne 1 ]]; then
        echo "Unzip the Luckfox OpenCV package here or set OPENCV_DIR to the directory containing OpenCVConfig.cmake." >&2
        exit 1
    fi
    OPENCV_DIR="$(dirname "${matches[0]}")"
fi
if [[ ! -f "$OPENCV_DIR/OpenCVConfig.cmake" ]]; then echo "Invalid OPENCV_DIR: $OPENCV_DIR" >&2; exit 1; fi
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Linux \
    -DCMAKE_SYSTEM_PROCESSOR=arm -DCMAKE_C_COMPILER="$cc" -DCMAKE_CXX_COMPILER="$cxx" \
    -DOpenCV_DIR="$(cd "$OPENCV_DIR" && pwd)"
cmake --build build --parallel 2
echo "Built build/amir"
