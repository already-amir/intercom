#include "config.h"
#include "preview.h"
#include "camera.h"
#include "lcd.h"
#include "timing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static volatile sig_atomic_t cancelled;
static void request_stop(int sig) { (void)sig; cancelled = 1; }

int main(int argc, char **argv)
{
    static struct preview v;
    long seconds = VIEW_SECONDS;
    v.live = argc >= 2 && !strcmp(argv[1], "live");
    if (v.live && argc == 3) {
        char *end;
        seconds = strtol(argv[2], &end, 10);
        if (*end || seconds < 1 || seconds > 3600) goto usage;
    } else if (argc != 2 || (!v.live && strcmp(argv[1], "camera"))) {
        goto usage;
    }
    signal(SIGINT, request_stop);
    signal(SIGTERM, request_stop);
    signal(SIGHUP, request_stop);
    umask(0077);

    /* A CLI request stands in for local PREVIEW (C02) during bring-up. */
    int result = 1;
    if (v.live && lcd_open()) { fprintf(stderr, "PANEL_BAD: startup\n"); return 1; }
    uint64_t start = now_ms();
    if (start == UINT64_MAX) goto done;
    v.view_by = start + (v.live ? (uint64_t)seconds * 1000 : 15000);
    if (cancelled) { result = 0; goto done; }
    fprintf(stderr, "VIDEO_ON\n");
    if (camera_open() != 0) { fprintf(stderr, "VIDEO_BAD: startup\n"); goto done; }
    uint64_t ready = now_ms(), report = ready;
    if (ready == UINT64_MAX) goto done;
    v.frame_by = ready + FRAME_GAP_MS;
    fprintf(stderr, "VIDEO_READY after %llu ms, waiting for first FRAME\n",
            (unsigned long long)(ready - start));
    unsigned count = 0;
    for (;;) {
        enum result r = preview_step(&v, &cancelled);
        if (r == CANCELLED) {
            if (cancelled || (v.live && v.frames)) result = 0;
            else fprintf(stderr, "Timeout before completing the test.\n");
            break;
        }
        if (r == CAMERA_ERROR) { fprintf(stderr, "VIDEO_BAD: read, format or frame timeout\n"); break; }
        if (r == PANEL_ERROR) { fprintf(stderr, "PANEL_BAD: SPI/GPIO\n"); break; }
        if (r == WAITING) { sleep_ms(5); continue; }
        uint64_t now = now_ms();
        if (now == UINT64_MAX) break;
        if (v.frames == 1) fprintf(stderr, "FRAME 1\n");
        if (now - report >= 2000) {
            fprintf(stderr, "%s %.1f fps\n", v.live ? "display" : "camera",
                    (v.frames - count) * 1000.0 / (double)(now - report));
            count = v.frames;
            report = now;
        }
        /* Let automatic exposure settle before taking the one diagnostic image. */
        if (!v.live && now - ready >= 3000) {
            result = save_bmp(&v.pixels, "amir-camera.bmp") != 0;
            if (!result) fprintf(stderr, "Saved amir-camera.bmp\n");
            break;
        }
    }
done:
    fprintf(stderr, "VIDEO_OFF, %u delivered\n", v.frames);
    if (v.live && lcd_close()) { fprintf(stderr, "PANEL_BAD: blanking\n"); result = 1; }
    camera_close();
    return result;
usage:
    fprintf(stderr, "Usage: %s camera | live [1..3600 seconds]\n", argv[0]);
    return 2;
}
