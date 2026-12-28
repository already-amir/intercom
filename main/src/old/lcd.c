#define _POSIX_C_SOURCE 200809L
#include "config.h"
#include "lcd.h"

#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <time.h>

static int spi_init(void)
{
    uint8_t mode = SPI_MODE_0;
    uint8_t bit = 8;
    uint32_t speed = SPI_SPEED;

    int fd = open(SPI_DEVICE, O_RDWR);

    if (fd < 0)
    {
        perror(SPI_DEVICE);
        return -1;
    }

    if (ioctl(fd, SPI_IOC_WR_MODE, &mode) < 0)
    {
        perror("SPI mode");
        close(fd);
        return -1;
    }

    if (ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, &bit) < 0)
    {
        perror("SPI bits per word");
        close(fd);
        return -1;
    }

    if (ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0)
    {
        perror("SPI speed");
        close(fd);
        return -1;
    }

    return fd;
}

static int write_bytes(int fd, const void *data, size_t len)
{

    ssize_t n;

    do
    {
        n = write(fd, data, len);

    } while (n < 0 && errno == EINTR);

    if (n < 0)
    {
        return -1;
    }
    if ((size_t)n != len)
    {
        errno = EIO;
        return -1;
    }
    return 0;
}
static int write_text(int fd, const char *text)
{
    return write_bytes(fd, text, strlen(text));
}
static int sys_write(const char *path, const char *text)
{
    int fd = open(path, O_WRONLY);
    if (fd < 0)
    {
        perror(path);
        return -1;
    }

    int res = write_text(fd, text);

    if (res < 0)
    {

        perror(path);
    }
    if (close(fd) < 0)
    {

        perror("close sysfs");
    }

    return res;
}

static int gpio_unexport(int pin)
{

    char number[16];
    snprintf(number, sizeof(number), "%d", pin);

    return sys_write("/sys/class/gpio/unexport", number);
}

static int gpio_output(int pin)
{

    char number[16];
    snprintf(number, sizeof(number), "%d", pin);
    if (sys_write("/sys/class/gpio/export", number) < 0)
    {

        return -1;
    }

    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/direction", pin);
    if (sys_write(path, "high") < 0)
    {
        gpio_unexport(pin);
        return -1;
    }
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0)
    {
        perror(path);
        gpio_unexport(pin);

        return -1;
    }

    return fd;
}

static int gpio_set(int fd, int high)
{
    if (lseek(fd, 0, SEEK_SET) < 0)
    {
        perror("gpio seek");
        return -1;
    }
    if (write_text(fd, high ? "1" : "0") < 0)
    {
        perror("gpio value");
        return -1;
    }
    return 0;
}

static int lcd_command(int spi_fd, int dc_fd, uint8_t cmd, const uint8_t *params, size_t len)
{
    if ((len > 0 && params == NULL))
    {
        errno = EINVAL;
        return -1;
    }

    if (gpio_set(dc_fd, 0) < 0)
    {
        return -1;
    }
    if (write_bytes(spi_fd, &cmd, 1) < 0)
    {
        int saved_errno = errno;

        perror("SPI command");

        gpio_set(dc_fd, 1);

        errno = saved_errno;
        return -1;
    }
    if (gpio_set(dc_fd, 1) < 0)
    {
        return -1;
    }
    if (len == 0)
    {
        return 0;
    }
    if (write_bytes(spi_fd, params, len) < 0)
    {
        perror("SPI parameters");
        return -1;
    }
    return 0;
}

struct lcd_step
{
    uint8_t cmd;
    uint8_t len;
    uint8_t params[12];
};

static int sleep_ms(unsigned int ms)
{
    struct timespec req = {
        .tv_sec = (time_t)(ms / 1000u),
        .tv_nsec = (long)(ms % 1000u) * 1000000L};

    struct timespec remaining;
    while (nanosleep(&req, &remaining) < 0)
    {
        if (errno != EINTR)
        {
            perror("nanosleep");
            return -1;
        }
        req = remaining;
    }
    return 0;
}

static int lcd_reset(int rst_fd)
{
    if (gpio_set(rst_fd, 1) < 0)
    {
        return -1;
    }
    if (sleep_ms(10) < 0)
    {
        return -1;
    }
    if (gpio_set(rst_fd, 0) < 0)
    {
        return -1;
    }
    if (sleep_ms(20) < 0)
    {
        gpio_set(rst_fd, 1);
        return -1;
    }
    if (gpio_set(rst_fd, 1) < 0)
    {
        return -1;
    }
    if (sleep_ms(150) < 0)
    {
        return -1;
    }
    return 0;
}

static const struct lcd_step init_seq[] =
    {
        {0xEF, 0, {0}},
        {0xEB, 1, {0x14}},
        {0xFE, 0, {0}},
        {0xEF, 0, {0}},
        {0xEB, 1, {0x14}},
        {0x84, 1, {0x40}},
        {0x85, 1, {0xFF}},
        {0x86, 1, {0xFF}},
        {0x87, 1, {0xFF}},
        {0x88, 1, {0x0A}},
        {0x89, 1, {0x21}},
        {0x8A, 1, {0x00}},
        {0x8B, 1, {0x80}},
        {0x8C, 1, {0x01}},
        {0x8D, 1, {0x01}},
        {0x8E, 1, {0xFF}},
        {0x8F, 1, {0xFF}},

        {0xB6, 2, {0x00, 0x00}},
        {0x36, 1, {LCD_MADCTL}}, /* MADCTL, scan direction and color order */
        {0x3A, 1, {0x05}},       /* COLMOD, 16-bit RGB565 over SPI */

        {0x90, 4, {0x08, 0x08, 0x08, 0x08}},
        {0xBD, 1, {0x06}},
        {0xBC, 1, {0x00}},
        {0xFF, 3, {0x60, 0x01, 0x04}},
        {0xC3, 1, {0x13}},
        {0xC4, 1, {0x13}},
        {0xC9, 1, {0x22}},
        {0xBE, 1, {0x11}},
        {0xE1, 2, {0x10, 0x0E}},
        {0xDF, 3, {0x21, 0x0C, 0x02}},

        {0xF0, 6, {0x45, 0x09, 0x08, 0x08, 0x26, 0x2A}},
        {0xF1, 6, {0x43, 0x70, 0x72, 0x36, 0x37, 0x6F}},
        {0xF2, 6, {0x45, 0x09, 0x08, 0x08, 0x26, 0x2A}},
        {0xF3, 6, {0x43, 0x70, 0x72, 0x36, 0x37, 0x6F}},
        {0xED, 2, {0x1B, 0x0B}},
        {0xAE, 1, {0x77}},
        {0xCD, 1, {0x63}},
        {0xE8, 1, {0x34}},
        {0x62, 12, {0x18, 0x0D, 0x71, 0xED, 0x70, 0x70, 0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70}},
        {0x63, 12, {0x18, 0x11, 0x71, 0xF1, 0x70, 0x70, 0x18, 0x13, 0x71, 0xF3, 0x70, 0x70}},
        {0x64, 7, {0x28, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x07}},
        {0x66, 10, {0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00}},
        {0x67, 10, {0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98}},
        {0x74, 7, {0x10, 0x85, 0x80, 0x00, 0x00, 0x4E, 0x00}},
        {0x98, 2, {0x3E, 0x07}},
};

static int lcd_configure(int spi_fd, int dc_fd, int rst_fd)
{
    if (lcd_reset(rst_fd) < 0)
    {
        return -1;
    }
    const size_t count = sizeof(init_seq) / sizeof(init_seq[0]);

    for (size_t i = 0; i < count; i++)
    {
        const struct lcd_step *step = &init_seq[i];
        if (step->len > sizeof(step->params))
        {
            errno = EINVAL;
            return -1;
        }
        if (lcd_command(spi_fd, dc_fd, step->cmd, step->params, step->len) < 0)
        {
            fprintf(stderr, "LCD init step %zu failed (0x%02X)\n", i, (unsigned int)step->cmd);
            return -1;
        }
    }

    uint8_t invert = LCD_INVERT ? 0x21 : 0x20;

    if (lcd_command(spi_fd, dc_fd, invert, NULL, 0) < 0)
    {
        return -1;
    }
    if (lcd_command(spi_fd, dc_fd, 0x11, NULL, 0) < 0)
    {
        return -1;
    }
    return sleep_ms(150);
}

static int lcd_window(int spi_fd, int dc_fd)
{
    const uint16_t last = SIDE - 1;
    const uint8_t limits[] = {0x00, 0x00, (uint8_t)(last >> 8), (uint8_t)(last & 0xFF)};
    if (lcd_command(spi_fd, dc_fd, 0x2A, limits, sizeof(limits)) < 0)
    {
        return -1;
    }
    if (lcd_command(spi_fd, dc_fd, 0x2B, limits, sizeof(limits)) < 0)
    {
        return -1;
    }
    if (lcd_command(spi_fd, dc_fd, 0x2C, NULL, 0) < 0)
    {
        return -1;
    }
    return 0;
}

static int lcd_transfer(int spi_fd, int dc_fd, const struct screen *img)
{
    static const uint8_t black[4096] = {0};
    if (lcd_window(spi_fd, dc_fd) < 0)
    {
        return -1;
    }

    size_t offset = 0;
    while (offset < FRAME_BYTES)
    {
        size_t chunk;
        if (FRAME_BYTES - offset < 4096)
        {
            chunk = FRAME_BYTES - offset;
        }
        else
        {
            chunk = 4096;
        }
        if (write_bytes(spi_fd, (img == NULL) ? black : img->data + offset, chunk) < 0)
        {
            perror("SPI pixels");
            return -1;
        }
        offset += chunk;
    }
    return 0;
}

enum lcd_state
{
    LCD_CLOSED,
    LCD_OPENING,
    LCD_AWAKE,
    LCD_READY
};

static struct
{
    int spi;
    int dc;
    int rst;
    enum lcd_state state;
} lcd = {
    .spi = -1,
    .dc = -1,
    .rst = -1,
    .state = LCD_CLOSED

};

int lcd_init(void)
{
    int saved_error;
    if (lcd.state != LCD_CLOSED)
    {
        errno = EBUSY;
        return -1;
    }

    lcd.state = LCD_OPENING;

    lcd.spi = spi_init();
    if (lcd.spi < 0)
    {
        goto fail;
    }

    lcd.dc = gpio_output(PIN_DC);
    if (lcd.dc < 0)
    {
        goto fail;
    }

    lcd.rst = gpio_output(PIN_RST);
    if (lcd.rst < 0)
    {
        goto fail;
    }

    if (lcd_configure(lcd.spi, lcd.dc, lcd.rst) < 0)
    {
        goto fail;
    }

    lcd.state = LCD_AWAKE;

    if (lcd_transfer(lcd.spi, lcd.dc, NULL) < 0)
    {
        goto fail;
    }

    if (lcd_command(lcd.spi, lcd.dc, 0x29, NULL, 0) < 0)
    {
        goto fail;
    }

    if (sleep_ms(30) < 0)
    {
        goto fail;
    }
    lcd.state = LCD_READY;
    return 0;

fail:

    saved_error = errno;
    lcd_close();
    errno = saved_error;
    return -1;
}

int lcd_show(const struct screen *img)
{
    if (lcd.state != LCD_READY)
    {
        errno = ENODEV;
        return -1;
    }

    if (img == NULL)
    {
        errno = EINVAL;
        return -1;
    }

    return lcd_transfer(lcd.spi, lcd.dc, img);
}

int lcd_brightness(int value)
{
    if (value < 0 || value > 100)
    {
        errno = EINVAL;
        return -1;
    }

    // to dooooo

    errno = ENOTSUP;
    return -1;
}

static void remember_error(int res, int *first_error)
{
    if (res < 0 && *first_error == 0)
    {
        *first_error = errno;
    }
}

static void release_gpio(int *fd, int pin, int *first_error)
{
    if (*fd < 0)
    {
        return;
    }
    remember_error(close(*fd), first_error);
    *fd = -1;
    remember_error(gpio_unexport(pin), first_error);
}


int lcd_close(void)
{
    int first_error=0;
    if (lcd.state == LCD_READY)
    {
        remember_error(lcd_transfer(lcd.spi, lcd.dc, NULL), &first_error);
        remember_error(lcd_command(lcd.spi, lcd.dc, 0x28, NULL, 0), &first_error);
        remember_error(lcd_command(lcd.spi, lcd.dc, 0x10, NULL, 0), &first_error);
        remember_error(sleep_ms(120), &first_error);
    }
    else if (lcd.state == LCD_AWAKE)
    {
        remember_error(lcd_command(lcd.spi, lcd.dc, 0x28, NULL, 0), &first_error);
        remember_error(lcd_command(lcd.spi, lcd.dc, 0x10, NULL, 0), &first_error);
        remember_error(sleep_ms(120), &first_error);
    }
    release_gpio(&lcd.rst, PIN_RST, &first_error);
    release_gpio(&lcd.dc, PIN_DC, &first_error);

    if (lcd.spi >= 0)
    {
        remember_error(close(lcd.spi), &first_error);
        lcd.spi = -1;
    }
    lcd.state = LCD_CLOSED;

    if (first_error != 0)
    {
        errno = first_error;
        return -1;
    }

    return 0;
}

