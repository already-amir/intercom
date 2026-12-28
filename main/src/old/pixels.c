
#include "frame.h"

static void put_pixel(struct screen *out, size_t index, uint16_t color)
{

    out->data[index * 2] = (uint8_t)(color >> 8);
    out->data[index * 2 + 1] = (uint8_t)(color & 0XFF);
}

void solid(struct screen *out, uint16_t rgb565)
{
    if (out == NULL)
    {
        return;
    }
    for (size_t i = 0; i < SIDE * SIDE; i++)
    {
        put_pixel(out, i, rgb565);
    }
}

// convert BGR888 to RGB565
int render(const struct frame *f, struct screen *out)
{

    if (f == NULL || out == NULL || f->data == NULL)
    {
        return -1;
    }

    if (f->width <= 0 || f->height <= 0) // to_do: max size of f.width/f.height
    {
        return -1;
    }

    size_t w = (size_t)f->width;
    size_t h = (size_t)f->height;

    if (w > SIZE_MAX / 3)
    {
        return -1;
    }

    size_t row_bytes = w * 3;

    if (f->stride < row_bytes || f->byte_size < row_bytes)
    {
        return -1;
    }

    if (h - 1 > (f->byte_size - row_bytes) / f->stride)
    {
        return -1;
    }

    size_t crop = (w < h) ? w : h;

    size_t left = (w - crop) / 2;
    size_t top = (h - crop) / 2;

    for (size_t y = 0; y < SIDE; y++)
    {
        size_t sy = top + y * crop / SIDE;
        const uint8_t *row = f->data + sy * f->stride;
        for (size_t x = 0; x < SIDE; x++)
        {

            size_t sx = left + x * crop / SIDE;

            const uint8_t *p = row + sx * 3;

            uint16_t r = (((uint16_t)p[2]) << 8) & 0xF800;
            uint16_t g = (((uint16_t)p[1]) << 3) & 0x07E0;
            uint16_t b = (((uint16_t)p[0]) >> 3) & 0x001F;

            uint16_t color = r | g | b;

            put_pixel(out, y * SIDE + x, color);
        }
    }
    return 0;
}