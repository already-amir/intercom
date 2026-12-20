#include "camera.h"
#include "config.h"
#include "lcd.h"
#include "preview.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>

static struct preview v;
static volatile sig_atomic_t stop;
static uint64_t fake_ms;
static int delivered, released, read_rc, lcd_rc, borrowed, cancel_during_read;
static uint8_t input[240][320 * 3 + 16]; /* force a non-trivial row stride */
static struct frame frame = {&input[0][0], 320, 240, sizeof input[0], sizeof input};

int __wrap_clock_gettime(clockid_t id, struct timespec *t)
{
    assert(id == CLOCK_MONOTONIC);
    t->tv_sec = (time_t)(fake_ms / 1000);
    t->tv_nsec = (long)(fake_ms % 1000) * 1000000;
    return 0;
}

int camera_read(struct frame *out)
{
    assert(!borrowed);
    if (cancel_during_read) stop = 1;
    if (read_rc == 1) { *out = frame; borrowed = 1; }
    return read_rc;
}

void camera_release(void)
{
    assert(borrowed);
    borrowed = 0;
    released++;
}

int lcd_show(const struct screen *s)
{
    assert(!borrowed && s == &v.pixels);
    delivered++;
    return lcd_rc;
}

static unsigned color(int x, int y)
{
    const uint8_t *p = v.pixels.data + 2 * (y * SIDE + x);
    return p[0] * 256u + p[1];
}

int main(void)
{
    solid(&v.pixels, 0xffff);
    assert(color(0,0) == 0xffff && color(239,239) == 0xffff);
    input[0][40*3+2] = 255;
    input[0][41*3+1] = 255;
    input[239][279*3] = 255;
    input[1][39*3+1] = input[1][280*3+1] = 255; /* cropped away */
    assert(render(&frame, &v.pixels) == 0);
    assert(color(0,0) == 0xf800 && color(1,0) == 0x07e0);
    assert(color(239,239) == 0x001f && color(0,1) == 0 && color(239,1) == 0);
    assert(save_bmp(&v.pixels, "test.bmp") == 0);
    struct frame bad = frame;
    bad.stride = 4;
    assert(render(&bad, &v.pixels) < 0);
    bad = frame; bad.bytes -= 17;
    assert(render(&bad, &v.pixels) < 0);
    uint8_t vertical[9] = {0,0,255, 0,255,0, 255,0,0};
    struct frame tall = {vertical,1,3,3,9};
    assert(!render(&tall, &v.pixels) && color(239,239) == 0x07e0);

    v.live = 1; v.view_by = 60000; v.frame_by = 1000;
    fake_ms = 300;
    assert(preview_step(&v, &stop) == WAITING);
    assert(v.frame_by == 1000 && !released && !delivered);
    fake_ms = 1000;
    assert(preview_step(&v, &stop) == CAMERA_ERROR);
    fake_ms = 1100; v.frame_by = 2000; read_rc = 1;
    assert(preview_step(&v, &stop) == DELIVERED);
    assert(v.frame_by == fake_ms + FRAME_GAP_MS && released == 1 && delivered == 1);
    lcd_rc = -1;
    assert(preview_step(&v, &stop) == PANEL_ERROR);
    assert(released == 2 && delivered == 2 && v.frames == 1);
    lcd_rc = 0; frame.bytes = 3;
    assert(preview_step(&v, &stop) == CAMERA_ERROR);
    assert(released == 3 && delivered == 2);
    frame.bytes = sizeof input;
    cancel_during_read = 1;
    assert(preview_step(&v, &stop) == CANCELLED);
    assert(released == 4 && delivered == 2 && !borrowed);
    stop = 0; cancel_during_read = 0; v.live = 0;
    assert(preview_step(&v, &stop) == DELIVERED);
    assert(released == 5 && delivered == 2);
    fake_ms = v.view_by;
    assert(preview_step(&v, &stop) == CANCELLED);
    assert(released == 5);
    puts("PASS: crop, stride, RGB565, invalid frames, timeout, cancellation, release, panel failure");
}
