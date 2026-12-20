#include "frame.h"

void solid(struct screen *out, uint16_t rgb565)
{
    for (size_t i = 0; i < FRAME_BYTES; i += 2) {
        out->data[i]     = (uint8_t)(rgb565 >> 8);
        out->data[i + 1] = (uint8_t)rgb565;
    }
}

int render(const struct frame *f, struct screen *out)
{
    if (!f || !out || !f->bgr || f->width < 1 || f->height < 1 ||
        f->width > 8192 || f->height > 8192) return -1;
    size_t row = 3u * (size_t)f->width;
    if (f->stride < row || f->bytes < row ||
        (size_t)(f->height - 1) > (f->bytes - row) / f->stride) return -1;

    /* Central square. 320x240 becomes columns 40..279 without stretching. */
    int n = f->width < f->height ? f->width : f->height;
    int left = (f->width - n) / 2, top = (f->height - n) / 2;
    uint8_t *dst = out->data;
    for (int y = 0; y < SIDE; ++y) {
        const uint8_t *line = f->bgr + (size_t)(top + y*n/SIDE) * f->stride;
        for (int x = 0; x < SIDE; ++x) {
            const uint8_t *p = line + 3 * (left + x*n/SIDE);
            unsigned b = p[0], g = p[1], r = p[2];
            uint16_t rgb565 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
            *dst++ = (uint8_t)(rgb565 >> 8);
            *dst++ = (uint8_t)rgb565;
        }
    }
    return 0;
}
