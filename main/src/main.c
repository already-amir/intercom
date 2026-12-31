#include <lvgl.h>
#include "hal/platform.h"
#include "app/door.h"
#include "ui/screens/home_screen.h"

int main(void)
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
    home_screen_render(lock_get_state());
    while (true)
    {
        lv_timer_handler();
        lock_process(lv_tick_get());
        home_screen_render(lock_get_state());
        platform_delay_ms(5);
    }
}