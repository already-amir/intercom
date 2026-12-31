#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H
#include <lvgl.h>
#include "app/door.h"

void home_screen_create(lv_obj_t *parent);
void home_screen_render(lock_state_t state);
#endif