#include "intercom.h"

/* Unsigned differences also work when a millisecond counter wraps around. */
void app_init(App *app)
{
    *app = (App){ .call = IDLE, .door = DOOR_UNKNOWN, .lock = LOCK_IDLE };
}

static void set_call(App *app, CallState state, uint32_t now)
{
    AudioMode audio = AUDIO_OFF;
    if (state == RINGING) audio = AUDIO_RING;
    if (state == TALKING) audio = AUDIO_DUPLEX;
    app->audio_error = !devices_audio(audio);
    if (state == TALKING && app->audio_error) {
        (void)devices_audio(AUDIO_OFF);
        state = IDLE;
    }
    app->call = state;
    app->call_since = now;
}

bool app_pulse_busy(const App *app, uint32_t now)
{
    return app->lock == LOCK_ACCEPTED && now - app->lock_since < RELEASE_MS;
}

void app_update(App *app, Inputs inputs, uint32_t now)
{
    app->door = inputs.door;
    uint32_t elapsed = now - app->call_since;
    if ((app->call == RINGING && elapsed >= RING_TIMEOUT_MS) ||
        (app->call == TALKING && elapsed >= TALK_TIMEOUT_MS))
        set_call(app, IDLE, now);

    if (inputs.bell_edge && app->call == IDLE)
        set_call(app, RINGING, now);

    if (app->lock != LOCK_IDLE && now - app->lock_since >= MESSAGE_MS)
        app->lock = LOCK_IDLE;
}

void app_command(App *app, Command command, uint32_t now)
{
    switch (command) {
    case CMD_ANSWER:
        if (app->call == RINGING) set_call(app, TALKING, now);
        break;
    case CMD_END:
        if (app->call != IDLE) set_call(app, IDLE, now);
        break;
    case CMD_UNLOCK:
        if (app_pulse_busy(app, now)) return;
        app->lock = devices_pulse(now, RELEASE_MS) ? LOCK_ACCEPTED : LOCK_FAILED;
        app->lock_since = now;
        break;
    }
}
