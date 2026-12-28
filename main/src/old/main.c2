/* LCD lesson. Start with demo(), then try the state and speed tests. */
#define _POSIX_C_SOURCE 200809L
#include "config.h"
#include "lcd.h"
#include "frame.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* EXPERIMENT 1: change these times in milliseconds. */
#define COLOR_MS   1000u
#define PATTERN_MS 5000u

static struct screen img;          /* One 115200-byte RGB565 frame. */
static volatile sig_atomic_t stopped;

static void on_stop(int sig)
{
    (void)sig;
    stopped = 1;                   /* Leave all I/O to the normal code. */
}

static int hold_ms(unsigned ms)
{
    struct timespec req = {
        .tv_sec = (time_t)(ms / 1000u),
        .tv_nsec = (long)(ms % 1000u) * 1000000L
    };
    struct timespec remaining;
    while (!stopped && nanosleep(&req, &remaining) < 0)
    {
        if (errno != EINTR)
            return -1;
        req = remaining;
    }
    return 0;
}

/* EXPERIMENT 2: solid() writes the high byte first. Inspect the console. */
static int show_color(uint16_t rgb565, unsigned ms)
{
    solid(&img, rgb565);
    fprintf(stderr, "RGB565 0x%04X   first bytes %02X %02X   %u ms\n",
            (unsigned)rgb565, (unsigned)img.data[0], (unsigned)img.data[1], ms);

    if (lcd_show(&img) < 0)
        return -1;
    return hold_ms(ms);
}

/* EXPERIMENT 3: swap the first and third bytes of just one BGR pixel. */
static int make_pattern(void)
{
    static const uint8_t bgr[] = {
        0,   0, 255,     0, 255,   0,   /* top: red, green */
        255, 0,   0,   255, 255, 255    /* bottom: blue, white */
    };
    const struct frame source = {
        .data = bgr,
        .width = 2,
        .height = 2,
        .stride = 6,
        .byte_size = sizeof(bgr)
    };
    if (render(&source, &img) < 0)
    {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

static int show_pattern(unsigned ms)
{
    fprintf(stderr, "Pattern   top: red / green   bottom: blue / white   %u ms\n", ms);
    if (make_pattern() < 0 || lcd_show(&img) < 0)
        return -1;
    return hold_ms(ms);
}

static int demo(void)
{
    /* Add 0xFFE0 (yellow), 0x07FF (cyan) or 0xF81F (magenta). */
    static const uint16_t colors[] = {0xF800, 0x07E0, 0x001F, 0xFFFF, 0x0000};
    const size_t count = sizeof(colors) / sizeof(colors[0]);

    for (size_t i = 0; i < count && !stopped; i++)
    {
        if (show_color(colors[i], COLOR_MS) < 0)
            return -1;
    }
    return stopped ? 0 : show_pattern(PATTERN_MS);
}

/* Re-send a steady image. Time only the calls to lcd_show(). */
static int bench(unsigned frames)
{
    struct timespec start, end;
    unsigned done = 0;
    if (make_pattern() < 0 || clock_gettime(CLOCK_MONOTONIC, &start) < 0)
        return -1;

    while (done < frames && !stopped)
    {
        if (lcd_show(&img) < 0)
            return -1;
        done++;
    }
    if (clock_gettime(CLOCK_MONOTONIC, &end) < 0)
        return -1;

    double seconds = (double)(end.tv_sec - start.tv_sec)
                   + (double)(end.tv_nsec - start.tv_nsec) / 1e9;
    if (done && seconds > 0.0)
    {
        fprintf(stderr, "%u frames   %.2f ms/frame   %.2f transfers/s\n",
                done, 1000.0 * seconds / done, done / seconds);
    }
    return 0;
}

/* Check errno only after a failure. No private lcd.c variable is needed. */
static int expect(const char *label, int result, int expected_error)
{
    int actual_error = errno;
    int ok = (expected_error == 0) ? (result == 0)
              : (result == -1 && actual_error == expected_error);
    fprintf(stderr, "[%s] %-22s  return=%d", ok ? "OK" : "FAIL", label, result);
    if (result < 0)
        fprintf(stderr, "  errno=%d (%s)", actual_error, strerror(actual_error));
    fputc('\n', stderr);
    return ok ? 0 : -1;
}

/* EXPERIMENT 4: same sequence as the resource-management exercise. */
static int states(void)
{
    if (expect("show before init", lcd_show(&img), ENODEV) < 0 ||
        expect("init", lcd_init(), 0) < 0 ||
        expect("init twice", lcd_init(), EBUSY) < 0 ||
        expect("show NULL", lcd_show(NULL), EINVAL) < 0 ||
        expect("brightness -1", lcd_brightness(-1), EINVAL) < 0 ||
        expect("brightness 50", lcd_brightness(50), ENOTSUP) < 0 ||
        expect("close", lcd_close(), 0) < 0 ||
        expect("close twice", lcd_close(), 0) < 0 ||
        expect("show after close", lcd_show(&img), ENODEV) < 0 ||
        expect("open again", lcd_init(), 0) < 0)
    {
        return -1;
    }
    return 0;  /* main closes the re-opened device. */
}

static int number(const char *text, int base, unsigned maximum, unsigned *out)
{
    char *end;
    if (!text[0] || text[0] == '-' || text[0] == '+' ||
        strspn(text, " \t\r\n\v\f") != 0)
        return -1;
    errno = 0;
    unsigned long n = strtoul(text, &end, base);
    if (errno || *end != '\0' || end == text || n > maximum)
        return -1;
    *out = (unsigned)n;
    return 0;
}

static void usage(const char *program)
{
    fprintf(stderr, "Usage: %s [demo | color HEX [ms] | pattern [ms] | states | bench [frames]]\n"
                    "Example: %s color FFE0 3000    (ms 0..60000, frames 1..1000)\n",
            program, program);
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "demo";
    unsigned rgb = 0, ms = PATTERN_MS, frames = 30;
    int valid = 0;

    /* Validate arguments before opening SPI or touching the pins. */
    if (!strcmp(mode, "demo") || !strcmp(mode, "states"))
        valid = argc <= 2;
    else if (!strcmp(mode, "color"))
        valid = (argc == 3 || argc == 4) &&
                number(argv[2], 16, 0xFFFFu, &rgb) == 0 &&
                (argc == 3 || number(argv[3], 10, 60000, &ms) == 0);
    else if (!strcmp(mode, "pattern"))
        valid = argc == 2 || (argc == 3 && number(argv[2], 10, 60000, &ms) == 0);
    else if (!strcmp(mode, "bench"))
        valid = argc == 2 || (argc == 3 && number(argv[2], 10, 1000, &frames) == 0 && frames > 0);

    if (!valid)
    {
        usage(argv[0]);
        return !strcmp(mode, "--help") ? EXIT_SUCCESS : 2;
    }

#ifdef LAB_HOST
    fprintf(stderr, "[HOST] Simulated SPI and GPIO. No hardware access.\n");
    if (!strcmp(mode, "bench"))
    {
        fprintf(stderr, "Use bench on the board to measure real transfer time.\n");
        return 2;
    }
#endif
    struct sigaction action = {0};
    action.sa_handler = on_stop;
    if (sigemptyset(&action.sa_mask) < 0 ||
        sigaction(SIGINT, &action, NULL) < 0 ||
        sigaction(SIGTERM, &action, NULL) < 0 ||
        sigaction(SIGHUP, &action, NULL) < 0)
    {
        perror("signal setup");
        return EXIT_FAILURE;
    }
    fprintf(stderr, "%s  DC=%d  RST=%d  requested SPI=%lu Hz\n",
            SPI_DEVICE, PIN_DC, PIN_RST, (unsigned long)SPI_SPEED);

    int result;
    if (!strcmp(mode, "states"))
    {
        result = states();
    }
    else
    {
        if (lcd_init() < 0)
        {
            perror("lcd_init");
            return EXIT_FAILURE;    /* lcd_init already cleaned up. */
        }

        if (stopped)
            result = 0;
        else if (!strcmp(mode, "color"))
            result = show_color((uint16_t)rgb, ms);
        else if (!strcmp(mode, "pattern"))
            result = show_pattern(ms);
        else if (!strcmp(mode, "bench"))
            result = bench(frames);
        else
            result = demo();

        if (result < 0)
            perror(mode);
    }

    if (lcd_close() < 0)
    {
        perror("lcd_close");
        result = -1;
    }
    if (stopped)
        fprintf(stderr, "Stopped.\n");
    return result < 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
