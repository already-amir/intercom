#include "platform.h"
#include "layout.h"
#include "lvgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

bool platform_open(void)
{
    const char *fb = getenv("INTERCOM_FB");
    const char *touch = getenv("INTERCOM_TOUCH");
    if (!fb || !*fb || !touch || !*touch) {
        fputs("Set INTERCOM_FB and INTERCOM_TOUCH to the verified fbdev / evdev nodes.\n", stderr);
        return false;
    }
    lv_display_t *d = lv_linux_fbdev_create();
    if (!d) return false;
    lv_linux_fbdev_set_file(d, fb);
    if (!lv_display_get_buf_active(d) ||
        lv_display_get_horizontal_resolution(d) != PANEL_W ||
        lv_display_get_vertical_resolution(d) != PANEL_H) {
        fprintf(stderr, "Expected an initialized %dx%d framebuffer. Check layout.h and the driver.\n",
                PANEL_W, PANEL_H);
        return false;
    }
    lv_indev_t *p = lv_evdev_create(LV_INDEV_TYPE_POINTER, touch);
    if (!p) { fprintf(stderr, "Cannot open touch input: %s\n", touch); return false; }
    lv_indev_set_display(p, d);
    return true;
}

void platform_controls(void) { }
const char *platform_label(void) { return "آزمون برد"; }

void platform_sleep(uint32_t ms)
{
    struct timespec delay = { .tv_nsec = (long)ms * 1000000L };
    nanosleep(&delay, NULL);
}
