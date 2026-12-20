#include "preview.h"
#include "config.h"
#include "camera.h"
#include "lcd.h"
#include "timing.h"
#include <stdio.h>

enum result preview_step(struct preview *v, const volatile sig_atomic_t *cancel)
{
    struct frame f = {0};
    uint64_t now = now_ms();
    if (now == UINT64_MAX) return CAMERA_ERROR;
    if (*cancel || now >= v->view_by) return CANCELLED;
    if (now >= v->frame_by) return CAMERA_ERROR;

    int got = camera_read(&f);
    now = now_ms();
    int stop = *cancel || (now != UINT64_MAX && now >= v->view_by);
    int expired = now >= v->frame_by;

    /* The camera can finish a read AFTER cancellation. Drop that frame too. */
    if (got == 1) {
        int ok = !stop && !expired && render(&f, &v->pixels) == 0;
        if (ok && v->frames == 0)
            fprintf(stderr, "Input %dx%d BGR -> 240x240 RGB565\n", f.width, f.height);
        camera_release(); /* one release, even if discarded, before slow SPI */
        if (stop) return CANCELLED;
        if (!ok) return CAMERA_ERROR;
    } else {
        if (stop) return CANCELLED;
        if (got < 0 || expired) return CAMERA_ERROR;
        return WAITING; /* NO_FRAME does not move frame_by */
    }

    now = now_ms();
    if (now == UINT64_MAX) return CAMERA_ERROR;
    if (*cancel || now >= v->view_by) return CANCELLED;
    if (now >= v->frame_by) return CAMERA_ERROR;
    if (v->live && lcd_show(&v->pixels) != 0) return PANEL_ERROR;
    now = now_ms();
    if (now == UINT64_MAX) return CAMERA_ERROR;
    v->frames++;
    v->frame_by = now + FRAME_GAP_MS;
    return DELIVERED;
}
