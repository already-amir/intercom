/* A 24-bit BMP of exactly what we would send to the panel, no JPEG dependency. */
#include "preview.h"
#include <stdio.h>

static void le32(uint8_t *p, unsigned x)
{
    for (unsigned i = 0; i < 4; i++) p[i] = (uint8_t)(x >> (8 * i));
}

int save_bmp(const struct screen *s, const char *path)
{
    uint8_t h[54] = {'B','M'}, row[SIDE * 3];
    _Static_assert((SIDE * 3) % 4 == 0, "rows need BMP padding");
    le32(h + 2, 54 + SIDE * SIDE * 3);
    le32(h + 10, 54);
    le32(h + 14, 40);
    le32(h + 18, SIDE);
    le32(h + 22, SIDE);
    h[26] = 1;
    h[28] = 24;
    le32(h + 34, SIDE * SIDE * 3);
    FILE *fp = fopen(path, "wb");
    if (!fp) { perror(path); return -1; }
    int ok = fwrite(h, 1, sizeof h, fp) == sizeof h;
    for (int y = SIDE - 1; ok && y >= 0; --y) {
        for (int x = 0; x < SIDE; x++) {
            const uint8_t *p = s->data + 2 * (y * SIDE + x);
            unsigned value = ((unsigned)p[0] << 8) | p[1];
            row[3*x]   = (uint8_t)((value & 31) * 255 / 31);
            row[3*x+1] = (uint8_t)(((value >> 5) & 63) * 255 / 63);
            row[3*x+2] = (uint8_t)((value >> 11) * 255 / 31);
        }
        ok = fwrite(row, 1, sizeof row, fp) == sizeof row;
    }
    if (fclose(fp) || !ok) { fprintf(stderr, "BMP write failed\n"); return -1; }
    return 0;
}
