#ifndef INTERCOM_DEVICES_H
#define INTERCOM_DEVICES_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { DOOR_UNKNOWN, DOOR_CLOSED, DOOR_OPEN } DoorPosition;
typedef enum { AUDIO_OFF, AUDIO_RING, AUDIO_DUPLEX } AudioMode;

typedef struct {
    bool bell_edge;           /* one event per debounced press */
    DoorPosition door;        /* unknown if no physical contact is fitted */
} Inputs;

/* Link one implementation: sim, board, or a test double. All calls are bounded.
 * An accepted pulse MUST end independently of the UI event loop on real hardware.
 * Success means accepted by the actuator, never proof that the door moved. */
bool devices_pulse(uint32_t now_ms, uint32_t duration_ms);
bool devices_audio(AudioMode mode);
Inputs devices_poll(uint32_t now_ms);

#endif
