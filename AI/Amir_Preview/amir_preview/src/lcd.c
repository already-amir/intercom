/* GC9A01, write-only 4-wire SPI. See README for the pinout and register sources. */
#include "config.h"
#include "lcd.h"
#include "timing.h"
#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

static int spi = -1, dc = -1, rst = -1;
static int awake;

static int send_bytes(int fd, const void *buf, size_t count)
{
    ssize_t n;
    do { n = write(fd, buf, count); } while (n < 0 && errno == EINTR);
    if (n == (ssize_t)count) return 0;
    if (n >= 0) errno = EIO;
    perror(fd == spi ? "SPI write" : "GPIO write");
    return -1;
}

static int sys_write(const char *path, const char *text)
{
    int fd = open(path, O_WRONLY);
    if (fd < 0) { perror(path); return -1; }
    int result = send_bytes(fd, text, strlen(text));
    close(fd);
    return result;
}

static void gpio_free(int pin)
{
    char num[12];
    snprintf(num, sizeof num, "%d", pin);
    sys_write("/sys/class/gpio/unexport", num);
}

static int gpio_output(int pin)
{
    char num[12], path[80];
    snprintf(num, sizeof num, "%d", pin);
    if (sys_write("/sys/class/gpio/export", num) < 0) {
        fprintf(stderr, "Cannot claim GPIO %d. Check pin mux and other users.\n", pin);
        return -1;
    }
    snprintf(path, sizeof path, "/sys/class/gpio/gpio%d/direction", pin);
    if (sys_write(path, "high") == 0) {
        snprintf(path, sizeof path, "/sys/class/gpio/gpio%d/value", pin);
        int fd = open(path, O_WRONLY);
        if (fd >= 0) return fd;
        perror(path);
    }
    gpio_free(pin);
    return -1;
}

static int level(int fd, int high)
{
    if (lseek(fd, 0, SEEK_SET) < 0) { perror("GPIO seek"); return -1; }
    return send_bytes(fd, high ? "1" : "0", 1);
}

/* Native CS0 is driven by the SPI controller. D/C is driven by this program. */
static int command(uint8_t op, const uint8_t *params, size_t n)
{
    if (level(dc, 0) || send_bytes(spi, &op, 1) || level(dc, 1)) return -1;
    return n ? send_bytes(spi, params, n) : 0;
}

static int configure_panel(void)
{
    /* Manufacturer register values for a common round panel, including power
       and positive/negative gamma. Some modules use a different profile. */
    static const struct { uint8_t op, n, payload[12]; } seq[] = {
        {0xef,0,{0}}, {0xeb,1,{0x14}}, {0xfe,0,{0}}, {0xef,0,{0}}, {0xeb,1,{0x14}},
        {0x84,1,{0x40}}, {0x85,1,{255}}, {0x86,1,{255}}, {0x87,1,{255}},
        {0x88,1,{10}}, {0x89,1,{0x21}}, {0x8a,1,{0}}, {0x8b,1,{0x80}},
        {0x8c,1,{1}}, {0x8d,1,{1}}, {0x8e,1,{255}}, {0x8f,1,{255}},
        {0xb6,2,{0,0}}, {0x36,1,{LCD_MADCTL}}, {0x3a,1,{5}},
        {0x90,4,{8,8,8,8}}, {0xbd,1,{6}}, {0xbc,1,{0}}, {0xff,3,{0x60,1,4}},
        {0xc3,1,{0x13}}, {0xc4,1,{0x13}}, {0xc9,1,{0x22}}, {0xbe,1,{0x11}},
        {0xe1,2,{16,14}}, {0xdf,3,{0x21,12,2}},
        {0xf0,6,{0x45,9,8,8,0x26,0x2a}}, {0xf1,6,{0x43,0x70,0x72,0x36,0x37,0x6f}},
        {0xf2,6,{0x45,9,8,8,0x26,0x2a}}, {0xf3,6,{0x43,0x70,0x72,0x36,0x37,0x6f}},
        {0xed,2,{0x1b,0x0b}}, {0xae,1,{0x77}}, {0xcd,1,{0x63}}, {0xe8,1,{0x34}},
        {0x62,12,{0x18,13,0x71,0xed,0x70,0x70,0x18,15,0x71,0xef,0x70,0x70}},
        {0x63,12,{0x18,17,0x71,0xf1,0x70,0x70,0x18,19,0x71,0xf3,0x70,0x70}},
        {0x64,7,{0x28,0x29,0xf1,1,0xf1,0,7}}, {0x66,10,{0x3c,0,0xcd,0x67,0x45,0x45,16,0,0,0}},
        {0x67,10,{0,0x3c,0,0,0,1,0x54,16,0x32,0x98}},
        {0x74,7,{16,0x85,0x80,0,0,0x4e,0}}, {0x98,2,{0x3e,7}}
    };
    sleep_ms(10);
    if (level(rst, 0)) return -1;
    sleep_ms(20);
    if (level(rst, 1)) return -1;
    sleep_ms(150);
    for (size_t i = 0; i < sizeof seq / sizeof seq[0]; i++)
        if (command(seq[i].op, seq[i].payload, seq[i].n)) return -1;

    if (command(LCD_INVERT ? 0x21 : 0x20, NULL, 0) || command(0x11, NULL, 0)) return -1;
    sleep_ms(150);
    awake = 1;
    return 0;
}

static int window(void)
{
    const uint8_t limits[] = {0, 0, 0, SIDE - 1};
    if (command(0x2a, limits, 4) || command(0x2b, limits, 4)) return -1;
    return command(0x2c, NULL, 0);
}

/* 8 rows at a time, 3840 bytes per transfer, below the usual 4096-byte limit. */
static int transfer(const struct screen *s)
{
    static const uint8_t black[8 * SIDE * 2] = {0};
    if (window()) return -1;
    for (size_t offset = 0; offset < FRAME_BYTES; offset += sizeof black)
        if (send_bytes(spi, s ? s->data + offset : black, sizeof black)) return -1;
    return 0;
}

int lcd_show(const struct screen *s)
{
    return awake && s ? transfer(s) : -1;
}

int lcd_open(void)
{
    uint8_t mode = SPI_MODE_0, bits = 8;
    uint32_t speed = SPI_HZ;
    spi = open(SPI_DEVICE, O_RDWR);
    if (spi < 0) { perror(SPI_DEVICE); return -1; }
    if (ioctl(spi, SPI_IOC_WR_MODE, &mode) < 0 ||
        ioctl(spi, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0 ||
        ioctl(spi, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0) {
        perror("SPI setup");
        goto fail;
    }
    dc = gpio_output(PIN_DC);
    if (dc < 0) goto fail;
    rst = gpio_output(PIN_RST);
    if (rst < 0 || configure_panel()) goto fail;
    if (transfer(NULL) || command(0x29, NULL, 0)) goto fail; /* black before display-on */
    sleep_ms(30);
    return 0;
fail:
    lcd_close();
    return -1;
}

int lcd_close(void)
{
    int result = 0;
    if (awake) {
        if (command(0x28, NULL, 0)) result = -1; /* hide the last image first */
        if (transfer(NULL)) result = -1;
        if (command(0x10, NULL, 0)) result = -1;
        sleep_ms(120);
        awake = 0;
    }
    if (rst >= 0) { close(rst); gpio_free(PIN_RST); rst = -1; }
    if (dc >= 0) { close(dc); gpio_free(PIN_DC); dc = -1; }
    if (spi >= 0) { close(spi); spi = -1; }
    return result;
}
