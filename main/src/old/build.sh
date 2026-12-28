#!/usr/bin/env bash
# Run from the project directory on Linux. Only 'board' uses the SDK.
SDK="/home/amir/Desktop/luckfox/luckfox-pico"
OPENCV_DIR="/home/amir/Desktop/luckfox/opencv-mobile-4.10.0-luckfox-pico/lib/cmake/opencv4"
set -euo pipefail
cd "$(dirname "$0")"
target="${1:-board}"
flags=(-std=c11 -O2 -Wall -Wextra -Wshadow -Wconversion -Werror=return-type -Werror=implicit-int -Werror=implicit-function-declaration -I.)
extra=()
case "$target" in
    board)
        toolchain=arm-rockchip830-linux-uclibcgnueabihf
        if [[ -n "${CROSS_COMPILE:-}" ]]; then
            cc="${CROSS_COMPILE}gcc"
        elif [[ -n "${SDK:-}" ]]; then
            cc="$SDK/tools/linux/toolchain/$toolchain/bin/$toolchain-gcc"
        else
            cc="$toolchain-gcc"
        fi
        output=build/lcd_lab
        ;;
    host)
        cc=gcc
        flags+=(-DLAB_HOST)
        extra=(host/sim.c -Wl,--wrap={open,close,ioctl,lseek,write})
        output=build/lcd_host
        ;;
    *) echo "Usage: bash build.sh [board|host]" >&2; exit 2 ;;
esac
if ! command -v "$cc" >/dev/null 2>&1; then
    echo "Missing compiler $cc. For the board, set SDK or CROSS_COMPILE." >&2
    exit 1
fi
for key in LCD_CHUNK_BYTES SPI_SPEED LCD_TRACE; do
    value="${!key:-}"
    if [[ -n "$value" ]]; then
        [[ "$value" =~ ^(0|[1-9][0-9]{0,8})$ ]] || { echo "Invalid $key" >&2; exit 2; }
        flags+=("-D$key=${value}u")
    fi
done
mkdir -p build
"$cc" "${flags[@]}" main.c lcd.c pixels.c "${extra[@]}" -o "$output" -lrt
echo "Built $output"
