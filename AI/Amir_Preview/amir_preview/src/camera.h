#pragma once
#include "frame.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Single owner, one open camera, at most one outstanding frame. */
int camera_open(void);
int camera_read(struct frame *out);   /* 1 = borrowed, 0 = no frame, -1 = error */
void camera_release(void);            /* exactly once for each 1 */
void camera_close(void);

#ifdef __cplusplus
}
#endif
