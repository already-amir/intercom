#include "runtime.h"
#include "ui.h"
#include "platform.h"
#include "lvgl.h"

static App app;
static Frame frame;
static bool online;

bool runtime_start(void)
{
    lv_init();
    if (!platform_open()) return false;
    app_init(&app);
    ui_create(&app, platform_label(), &frame);
    platform_controls();
    return true;
}

void runtime_step(void)
{
    uint32_t now = lv_tick_get();
    app_update(&app, devices_poll(now), now);
    FrameStatus status = camera_read(&frame, now);
    if (status != FRAME_UNCHANGED) online = status == FRAME_NEW;
    ui_render(now, status);
    lv_timer_handler();
}

const App *runtime_model(void) { return &app; }
bool runtime_camera_online(void) { return online; }
