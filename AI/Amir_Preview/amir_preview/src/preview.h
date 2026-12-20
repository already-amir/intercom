#pragma once
#include <signal.h>
#include <stdint.h>
#include "frame.h"

enum result { WAITING, DELIVERED, CANCELLED, CAMERA_ERROR, PANEL_ERROR };

struct preview {
    struct screen pixels;
    uint64_t view_by, frame_by;
    unsigned frames;
    int live;              /* 0 for camera-only diagnostics */
};

/* One synchronous read attempt. The caller owns start and stop. */
enum result preview_step(struct preview *v, const volatile sig_atomic_t *cancel);
int save_bmp(const struct screen *s, const char *path);
