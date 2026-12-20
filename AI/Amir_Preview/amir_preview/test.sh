#!/bin/sh
# Host Linux only. Does not use target hardware or OpenCV.
set -eu
cd "$(dirname "$0")"
mkdir -p build/test
cc -std=gnu11 -O2 -Wall -Wextra -Werror -Isrc tests/test.c src/pixels.c \
   src/preview.c src/snapshot.c -Wl,--wrap=clock_gettime -o build/test/core
cc -std=gnu11 -O2 -Wall -Wextra -Werror -fsyntax-only src/*.c
cd build/test
./core
