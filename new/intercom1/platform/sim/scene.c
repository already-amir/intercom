/* A synthetic RGB565 test feed. No file, network or camera is required.
 * The sliding gate follows the simulated door, even if its contact is missing. */
#include "sim.h"

static uint16_t rgb(unsigned c)
{
    return (uint16_t)(((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 0x1f));
}

static void rect(Frame *f, int x, int y, int w, int h, unsigned color)
{
    uint16_t p = rgb(color);
    for (int j = y; j < y + h; ++j) {
        if (j < 0 || j >= PREVIEW_H) continue;
        for (int i = x; i < x + w; ++i)
            if (i >= 0 && i < PREVIEW_W) f->rgb[j][i] = p;
    }
}

static void oval(Frame *f, int x, int y, int a, int b, unsigned c)
{
    for (int j = -b; j <= b; ++j) {
        int i = a;
        while (i > 0 && i*i*b*b + j*j*a*a > a*a*b*b) --i;
        rect(f, x-i, y+j, 2*i+1, 1, c);
    }
}

static void plant(Frame *f, int x, int y, int h)
{
    oval(f, x-6, y, 34, 4, 0xb39c88);
    rect(f, x-3, y-h, 6, h, 0x76513b);
    oval(f, x, y-h+6, 18, h/2, 0x195954);
    oval(f, x+5, y-h, 14, h/2, 0x32755b);
    oval(f, x+9, y-h-9, 8, h/3, 0x60965d);
    for (int i = 0; i < 32; ++i) {
        rect(f, x-23+i/6, y-32+i, 46-i/6*2, 1, 0xb75938);
        rect(f, x-5, y-32+i, 28-i/6, 1, 0xe68c59);
    }
    rect(f, x-25, y-34, 50, 6, 0xf4a26a);
}

static void lamp(Frame *f, int x)
{
    rect(f, x-10, 78, 20, 33, 0x33474b);
    rect(f, x-7, 85, 14, 19, 0xffdd94);
    rect(f, x-4, 86, 8, 17, 0xfff4bf);
}

void scene_render(Frame *f, uint32_t now, bool door_open)
{
    rect(f, 0, 0, 480, 270, 0x7fbcca);
    oval(f, 357, 33, 21, 21, 0xffe3a8);
    int cloud = (int)((now / 100) % 625) - 70;
    oval(f, cloud, 24, 46, 7, 0xc3e0df);
    oval(f, cloud+11, 18, 19, 9, 0xc3e0df);
    rect(f, 0, 48, 480, 150, 0x43736c);
    for (int k = 0; k < 15; ++k)
        oval(f, 34*k, 54+k%3*5, 28, 12+(k*31)%22, k%2 ? 0x347262 : 0x508765);
    rect(f, 0, 116, 480, 130, 0xd2c6af);
    for (int j = 0; j < 154; ++j)
        rect(f, 211-j/2, 116+j, 58+j, 1, 0xffebc8);
    rect(f, 0, 218, 480, 52, 0xc6b39e);
    for (int j = 0; j < 52; ++j)
        rect(f, 148-j*2, 218+j, 184+j*4, 1, 0xf4dcc0);
    for (int j = 223; j < 270; j += 19)
        rect(f, 0, j, 480, 2, 0xae9785);

    /* Gate slides behind the right wall. */
    int gate = door_open ? 308 : 142;
    rect(f, gate, 60, 196, 160, 0x183f47);
    for (int x = gate+7; x < gate+190; x += 13) {
        rect(f, x, 66, 11, 148, 0x25616a);
        rect(f, x, 66, 2, 148, 0x3c7881);
    }
    rect(f, gate+14, 121, 7, 46, 0x172f39);
    rect(f, gate+15, 121, 4, 41, 0xeeb671);
    for (int side = 0; side < 2; ++side) {
        int x = side ? 334 : 0;
        rect(f, x, 69, 146, 151, 0xeac09b);
        rect(f, x, 62, 146, 9, 0xf8d9b6);
        for (int j = 0; j < 140; ++j)
            rect(f, x, 71+j, 145-j, 1, 0xd9a789);
        int post = side ? 334 : 79;
        rect(f, post, 40, 67, 181, 0xf7d7ac);
        rect(f, post, 41, 10, 180, 0xd39771);
        rect(f, post, 43, 67, 6, 0xd4a680);
        rect(f, post-4, 35, 75, 9, 0xffe3bb);
        lamp(f, post+37);
    }
    plant(f, 62, 238, 92);
    plant(f, 415, 239, 81);
    plant(f, 364, 236, 48);
    /* A moving test marker makes a frozen stream immediately visible. */
    rect(f, 0, 267, 480, 3, 0x123a40);
    rect(f, (int)((now/16)%520)-40, 267, 40, 3, 0x56e8c1);
}
