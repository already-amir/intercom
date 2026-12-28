#pragma once
#include <stddef.h>
#include <stdint.h>

enum
{
    SIDE = 240,
    FRAME_BYTES = SIDE * SIDE * 2
};

struct frame
{
    const uint8_t *data; // BGR888
    int width;
    int height;
    size_t stride;
    size_t byte_size;
};

struct screen
{
    uint8_t data[FRAME_BYTES];
};

int render(const struct frame *f, struct screen *out);

void solid(struct screen *out, uint16_t rgb565);
