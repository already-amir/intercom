#include <lvgl.h>
#include "hal/platform.h"
#include "app/door.h"
#include "ui/screens/home_screen.h"

int main()
{

    lv_init();
    if (!platform_init())
    {
        return 1;
    }
    if (lock_init() != 0)
    {
        return 1;
    }
    home_screen_create(lv_screen_active());
    while (true)
    {
        lv_timer_handler();
        lock_process(lv_tick_get());
        platform_delay_ms(5);
    }
}