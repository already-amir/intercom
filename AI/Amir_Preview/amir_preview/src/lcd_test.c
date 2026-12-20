#include "lcd.h"
#include "timing.h"
#include <stdio.h>
#include <signal.h>

static volatile sig_atomic_t stopped;
static void cancel_test(int sig) { (void)sig; stopped = 1; }

int main(void)
{
    static struct screen test;
    const uint16_t colors[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0};
    const char *names[] = {"red", "green", "blue", "white", "black"};
    signal(SIGINT, cancel_test);
    signal(SIGTERM, cancel_test);
    signal(SIGHUP, cancel_test);
    if (lcd_open()) return 1;
    for (unsigned i = 0; !stopped && i < sizeof colors / sizeof colors[0]; ++i) {
        fprintf(stderr, "%s\n", names[i]);
        solid(&test, colors[i]);
        if (lcd_show(&test)) { lcd_close(); return 1; }
        sleep_ms(1000);
    }
    return lcd_close() != 0;
}
