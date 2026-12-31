#include <lvgl.h>
#include "hal/platform.h"
#include "app/door.h"
#include "ui/screens/home_screen.h"
#include "app/app.h"
int main(void)
{

    lv_init();
    if (!platform_init())
    {
        return 1;
    }

    if (!app_init())
    {
        return 1;
    }
    
    home_screen_create(lv_screen_active());
    app_view_t view = app_get_view();
    home_screen_render(&view);
    while (true)
    {
        lv_timer_handler();
        app_process(lv_tick_get());
        view = app_get_view();
        home_screen_render(&view);
        platform_delay_ms(5);
    }
}