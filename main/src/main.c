#include <lvgl.h>
#include <SDL2/SDL.h>

#include "ui/screens/home_screen.h"

int main()
{

    lv_init();

    if (lv_sdl_window_create(854, 480) == NULL || lv_sdl_mouse_create() == NULL)
    {
        fprintf(stderr, "Simulator initialization failed: %s\n",
                SDL_GetError());
        return 1;
    }

    home_screen_create(lv_screen_active());
    while (true)
    {
        lv_timer_handler();
        SDL_Delay(5);
    }
}