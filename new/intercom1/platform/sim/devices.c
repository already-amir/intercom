#include "devices.h"
#include "sim.h"
#include <stdio.h>

static bool bell, lock_fault, missing_contact, moving, open_now, relay;
static uint32_t start, pulse_length;

void sim_ring(void) { bell = true; }
void sim_set_lock_fault(bool fault) { lock_fault = fault; }
void sim_set_contact_missing(bool missing) { missing_contact = missing; }
bool sim_door_open(void) { return open_now; }

bool devices_pulse(uint32_t now, uint32_t ms)
{
    if (lock_fault || relay) {
        puts("[sim] pulse rejected");
        return false;
    }
    printf("[sim] relay ON for %u ms\n", (unsigned)ms);
    start = now;
    pulse_length = ms;
    relay = moving = true;
    return true;
}

bool devices_audio(AudioMode mode)
{
    const char *names[] = { "off", "ring", "duplex" };
    printf("[sim] audio state = %s (silent)\n", names[mode]);
    return true;
}

Inputs devices_poll(uint32_t now)
{
    uint32_t elapsed = now - start;
    if (relay && elapsed >= pulse_length) {
        relay = false;
        puts("[sim] relay OFF");
    }
    /* Simulate a visitor pushing the door and a closer returning it.
       This is a separate signal with timings independent of the pulse. */
    if (moving && elapsed >= 350) open_now = true;
    if (moving && elapsed >= 4500) moving = open_now = false;
    Inputs in = { .bell_edge = bell, .door = DOOR_UNKNOWN };
    if (!missing_contact) in.door = open_now ? DOOR_OPEN : DOOR_CLOSED;
    bell = false;
    return in;
}
