#define _POSIX_C_SOURCE 200809L
#include "lcd.h"
#include "frame.h"
#include <stdio.h>
#include <time.h>
#include <errno.h>

static struct screen img;

static int hold_ms(unsigned ms)
{
    struct timespec req = {
        .tv_sec = (time_t)(ms / 1000u),
        .tv_nsec = (long)(ms % 1000u) * 1000000L
    };
    struct timespec remaining;
    while (nanosleep(&req, &remaining) < 0)
    {
        if (errno != EINTR)
            return -1;
        req = remaining;
    }
    return 0;
}

int main(void)
{
    int result = 0;
    if (lcd_init() < 0)
    {
        perror("lcd_init");
        if (lcd_close() < 0)
        {
            perror("lcd_close");
            result = 1;
        }
        result = 1;
    }

    
    printf("hii\n");
    solid(&img, 0xFFFF);
    
    

    if (lcd_show(&img) < 0)
    {
        perror("lcd_show");
        result = 1;
    }
    hold_ms(10000);
    

    if (lcd_close() < 0)
    {
        perror("lcd_close");
        result = 1;
    }

    return result;
}