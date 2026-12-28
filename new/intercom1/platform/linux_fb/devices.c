#include "devices.h"
#include "camera.h"
#include <stdio.h>

/* Bring-up stubs: replace each function with the selected board's driver.
 * The board target must never claim a physical action has succeeded here. */
bool devices_pulse(uint32_t now, uint32_t duration)
{
    (void)now; (void)duration;
    fputs("Lock adapter is not configured. No output changed.\n", stderr);
    return false;
}

bool devices_audio(AudioMode mode) { return mode == AUDIO_OFF; }

Inputs devices_poll(uint32_t now)
{
    (void)now;
    return (Inputs){ .door = DOOR_UNKNOWN, .bell_edge = false };
}

FrameStatus camera_read(Frame *dst, uint32_t now)
{
    (void)dst; (void)now;
    return FRAME_OFFLINE;
}
