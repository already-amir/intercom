#ifndef INTERCOM_H
#define INTERCOM_H

#include "devices.h"

enum {
    RING_TIMEOUT_MS = 20000,
    TALK_TIMEOUT_MS = 90000,
    RELEASE_MS = 1500,
    MESSAGE_MS = 3000
};

typedef enum { IDLE, RINGING, TALKING } CallState;
typedef enum { CMD_ANSWER, CMD_END, CMD_UNLOCK } Command;
typedef enum { LOCK_IDLE, LOCK_ACCEPTED, LOCK_FAILED } LockResult;

typedef struct {
    CallState call;
    DoorPosition door;
    LockResult lock;
    bool audio_error;
    uint32_t call_since, lock_since;
} App;

void app_init(App *app);
void app_update(App *app, Inputs inputs, uint32_t now);
void app_command(App *app, Command command, uint32_t now);
bool app_pulse_busy(const App *app, uint32_t now);

#endif
