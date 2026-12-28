#include "runtime.h"
#include "lvgl.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static void run_for(uint32_t duration)
{
    uint32_t start = SDL_GetTicks();
    do { runtime_step(); SDL_Delay(5); }
    while (SDL_GetTicks() - start < duration);
}

static void click(int x, int y)
{
    SDL_Event e = {0};
    e.type = SDL_MOUSEBUTTONDOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.windowID = UINT32_MAX; /* default LVGL display */
    e.button.x = x;
    e.button.y = y;
    SDL_PushEvent(&e);
    run_for(40);
    e.type = SDL_MOUSEBUTTONUP;
    SDL_PushEvent(&e);
    run_for(85);
}

/* Opt in with INTERCOM_CAPTURE=1. Never writes files during a normal ctest. */
static void snapshot(const char *file)
{
    if (!getenv("INTERCOM_CAPTURE")) return;
    SDL_Renderer *renderer = lv_sdl_window_get_renderer(lv_display_get_default());
    int w, h;
    if (SDL_GetRendererOutputSize(renderer, &w, &h)) exit(2);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s || SDL_RenderReadPixels(renderer, NULL, s->format->format, s->pixels, s->pitch)
        || SDL_SaveBMP(s, file)) exit(2);
    SDL_FreeSurface(s);
}

int main(void)
{
    CHECK(runtime_start());
    const App *a = runtime_model();
    run_for(160);
    CHECK(a->call == IDLE && a->door == DOOR_CLOSED && runtime_camera_online());
    snapshot("idle.bmp");
    click(704, 517);
    CHECK(a->call == RINGING);
    snapshot("ring.bmp");
    click(390, 419);
    CHECK(a->call == TALKING);
    click(646, 419);
    CHECK(a->lock == LOCK_ACCEPTED);
    run_for(425);
    CHECK(a->door == DOOR_OPEN);
    snapshot("open.bmp");
    click(130, 419);
    CHECK(a->call == IDLE);
    click(490, 519);
    CHECK(!runtime_camera_online());
    click(110, 519);
    CHECK(a->door == DOOR_UNKNOWN);
    click(300, 519);
    run_for(RELEASE_MS);
    click(650, 420);
    CHECK(a->lock == LOCK_FAILED && a->door == DOOR_UNKNOWN);
    snapshot("fault.bmp");
    click(490, 519);
    CHECK(runtime_camera_online());
    click(110, 519);
    run_for(2600);
    CHECK(a->door == DOOR_CLOSED);
    puts("PASS: SDL input, LVGL widgets, simulated devices and fault injection");
    return EXIT_SUCCESS;
}
