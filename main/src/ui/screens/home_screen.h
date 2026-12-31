#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H
#include <lvgl.h>
#include "app/app.h"

void home_screen_create(lv_obj_t *parent);
void home_screen_render(const app_view_t *view);
#endif