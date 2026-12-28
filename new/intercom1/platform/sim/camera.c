#include "sim.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

/* Optional local raw clip, prepared once with ffmpeg. Never capture live
 * hardware in the UI thread. Only map a finished, unchanging regular file. */
static const Frame *clip;
static size_t frames;
static bool offline, ready;
static uint32_t last;

bool sim_video_init(void)
{
    const char *path = getenv("INTERCOM_VIDEO");
    if (!path || !*path) return true;
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) { perror(path); return false; }
    struct stat s;
    if (fstat(fd, &s) || !S_ISREG(s.st_mode) || s.st_size <= 0 ||
        (uintmax_t)s.st_size > SIZE_MAX || s.st_size % (off_t)sizeof(Frame)) {
        fprintf(stderr, "Expected a 480x270 rgb565le raw file, 259200 bytes per frame.\n");
        close(fd);
        return false;
    }
    size_t bytes = (size_t)s.st_size;
    void *p = mmap(NULL, bytes, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (p == MAP_FAILED) { perror("mmap"); return false; }
    clip = p;
    frames = bytes / sizeof(Frame);
    return true;
}

bool sim_has_video(void) { return clip != NULL; }
void sim_camera_disconnect(bool value) { offline = value; ready = false; }

FrameStatus camera_read(Frame *dst, uint32_t now)
{
    if (offline) return FRAME_OFFLINE;
    if (ready && now - last < 80) return FRAME_UNCHANGED;
    last = now;
    ready = true;
    if (clip) memcpy(dst, &clip[(now / 80) % frames], sizeof(Frame));
    else scene_render(dst, now, sim_door_open());
    return FRAME_NEW;
}
