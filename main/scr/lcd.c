#include "config.h"
#include "lcd.h"

#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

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
