#pragma once
#include "frame.h"

static void put_pixel(struct screen *out, size_t index, uint16_t color)
{

    uint8_t high = (uint8_t)(color >> 8);
    uint8_t low = (uint8_t)(color & 0XFF);

    out->data[index * 2];
    out->data[index * 2 + 1];
}

void solid(struct screen *out, uint16_t rgb565)
{
    if (out == NULL)
    {
        return;
    }
    for (int i = 0; i <= SIDE * SIDE; i++)
    {
        put_pixel(out, i, rgb565);
    }
}

int render(const struct frame *f, struct screen *out)
{

    if (f == NULL || out == NULL || f->data == NULL)
    {
        return -1;
    }

    if (f->width <= 0 || f->height <= 0)
    {
        return -1;
    }

    size_t row_byte = (size_t)f->width * 3;

    if (f->stride < row_byte)
    {
        return -1;
    }
}