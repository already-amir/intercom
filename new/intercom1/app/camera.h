#ifndef INTERCOM_CAMERA_H
#define INTERCOM_CAMERA_H

#include <stdint.h>

/* A preview frame, not the native LCD mode or the sensor capture resolution.
 * Rows are packed in native-endian RGB565. The UI owns the output buffer.
 * Only FRAME_NEW may modify it. Never retain the pointer in a worker. */
enum { PREVIEW_W = 480, PREVIEW_H = 270 };
typedef struct { uint16_t rgb[PREVIEW_H][PREVIEW_W]; } Frame;
typedef enum { FRAME_OFFLINE, FRAME_UNCHANGED, FRAME_NEW } FrameStatus;
FrameStatus camera_read(Frame *dst, uint32_t now);

#endif
