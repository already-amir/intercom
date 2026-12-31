#include "hal/platform.h"

#include <lvgl.h>
#include <SDL2/SDL.h>
#include <stdio.h>

bool platform_init(void)
{
    lv_display_t *display = lv_sdl_window_create(854, 480);

    if (display == NULL ||
        lv_sdl_window_get_renderer(display) == NULL ||
        lv_sdl_mouse_create() == NULL)
    {
        fprintf(stderr, "Simulator initialization failed: %s\n",
                SDL_GetError());

        return false;
    }

    return true;
}

void platform_delay_ms(uint32_t ms)
{
    SDL_Delay(ms);
}

