#include "intercom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A completely deterministic fake: no real time, GPIO or LVGL. */
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)
static unsigned pulses;
static uint32_t length;
static AudioMode audio;
static bool lock_ok = true, audio_ok = true;

bool devices_pulse(uint32_t now, uint32_t duration)
{
    (void)now;
    ++pulses;
    length = duration;
    return lock_ok;
}

bool devices_audio(AudioMode mode)
{
    audio = mode;
    return audio_ok;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    const char *test = argv[1];
    Inputs bell = { true, DOOR_CLOSED }, silent = { false, DOOR_UNKNOWN };
    App a;
    app_init(&a);
    CHECK(a.call == IDLE && a.door == DOOR_UNKNOWN && pulses == 0);
    if (!strcmp(test, "ring")) {
        app_command(&a, CMD_ANSWER, 0);
        CHECK(a.call == IDLE);
        app_update(&a, bell, 10);
        CHECK(a.call == RINGING && audio == AUDIO_RING);
        app_update(&a, bell, 300);
        CHECK(a.call_since == 10);
        app_command(&a, CMD_END, 301);
        CHECK(a.call == IDLE && audio == AUDIO_OFF && pulses == 0);
    } else if (!strcmp(test, "timeout")) {
        app_update(&a, bell, 10);
        app_update(&a, silent, 10 + RING_TIMEOUT_MS - 1);
        CHECK(a.call == RINGING);
        app_update(&a, silent, 10 + RING_TIMEOUT_MS);
        CHECK(a.call == IDLE && audio == AUDIO_OFF);
    } else if (!strcmp(test, "call")) {
        app_update(&a, bell, 0);
        app_command(&a, CMD_ANSWER, 20);
        app_update(&a, bell, 30);
        CHECK(a.call == TALKING && audio == AUDIO_DUPLEX);
        app_update(&a, silent, 20 + TALK_TIMEOUT_MS);
        CHECK(a.call == IDLE && audio == AUDIO_OFF);
    } else if (!strcmp(test, "release")) {
        app_command(&a, CMD_UNLOCK, 100);
        CHECK(pulses == 1 && length == RELEASE_MS && a.lock == LOCK_ACCEPTED);
        CHECK(a.door == DOOR_UNKNOWN);
        app_command(&a, CMD_UNLOCK, 100 + RELEASE_MS - 1);
        CHECK(pulses == 1);
        app_update(&a, (Inputs){false, DOOR_OPEN}, 100 + RELEASE_MS);
        CHECK(!app_pulse_busy(&a, 100 + RELEASE_MS) && a.door == DOOR_OPEN);
        app_update(&a, silent, 100 + MESSAGE_MS);
        CHECK(a.lock == LOCK_IDLE && a.door == DOOR_UNKNOWN);
        app_command(&a, CMD_UNLOCK, 101 + MESSAGE_MS);
        CHECK(pulses == 2);
    } else if (!strcmp(test, "failure")) {
        lock_ok = false;
        app_update(&a, bell, 10);
        app_command(&a, CMD_UNLOCK, 11);
        CHECK(a.lock == LOCK_FAILED && a.door == DOOR_CLOSED && a.call == RINGING);
        CHECK(!app_pulse_busy(&a, 12));
        lock_ok = true;
        app_command(&a, CMD_UNLOCK, 13);
        CHECK(a.lock == LOCK_ACCEPTED && a.door == DOOR_CLOSED);
    } else if (!strcmp(test, "rollover")) {
        uint32_t start = UINT32_MAX - 80;
        app_update(&a, bell, start);
        app_command(&a, CMD_UNLOCK, start);
        CHECK(app_pulse_busy(&a, 100));
        app_update(&a, silent, start + RING_TIMEOUT_MS);
        CHECK(a.call == IDLE && a.lock == LOCK_IDLE);
    } else if (!strcmp(test, "audio")) {
        app_update(&a, bell, 0);
        audio_ok = false;
        app_command(&a, CMD_ANSWER, 2);
        CHECK(a.call == IDLE && a.audio_error && audio == AUDIO_OFF);
    } else return 2;
    return EXIT_SUCCESS;
}
