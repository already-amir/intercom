#pragma once
#include <stddef.h>
#include <stdint.h>

enum { SIDE = 240, FRAME_BYTES = SIDE * SIDE * 2 };

/* The camera owns the BGR bytes until camera_release(). */
struct frame {
    const uint8_t *bgr;
    int width, height;
    size_t stride;       /* bytes between successive rows */
    size_t bytes;        /* accessible bytes starting at bgr */
};

/* Bytes ready for SPI, most significant byte of each RGB565 pixel first. */
struct screen { uint8_t data[FRAME_BYTES]; };
int render(const struct frame *f, struct screen *out);
void solid(struct screen *out, uint16_t rgb565);
