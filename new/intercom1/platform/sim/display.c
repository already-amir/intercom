#include "platform.h"
#include "sim.h"
#include "layout.h"
#include "lvgl.h"
#include <SDL.h>
#include <stdio.h>

enum { BAR_H = 76 };
static lv_display_t *display;

bool platform_open(void)
{
    if (!sim_video_init()) return false;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL video: %s. Launch in a graphical Ubuntu desktop.\n", SDL_GetError());
        return false;
    }
    display = lv_sdl_window_create(PANEL_W, PANEL_H + BAR_H);
    if (!display || !lv_sdl_window_get_renderer(display)) {
        fprintf(stderr, "Cannot create SDL window: %s\n", SDL_GetError());
        return false;
    }
    lv_sdl_window_set_title(display, "Intercom | LVGL simulator");
    lv_sdl_window_set_resizeable(display, false);
    return lv_sdl_mouse_create() != NULL;
}

const char *platform_label(void)
{
    return sim_has_video() ? "فیلم آزمایشی" : "شبیه ساز";
}

void platform_sleep(uint32_t ms) { SDL_Delay(ms); }

static void lab_event(lv_event_t *e)
{
    lv_obj_t *button = lv_event_get_target(e);
    bool active = lv_obj_has_state(button, LV_STATE_CHECKED);
    switch (*(int *)lv_event_get_user_data(e)) {
    case 0: sim_set_contact_missing(active); break;
    case 1: sim_set_lock_fault(active); break;
    case 2: sim_camera_disconnect(active); break;
    case 3: sim_ring(); break;
    }
}

/* Only the simulator owns the strip below the physical 800x480 area. */
void platform_controls(void)
{
    static int ids[] = { 0, 1, 2, 3 };
    const char *names[] = { "قطع حسگر", "خرابی قفل", "قطع دوربین", "زنگ ورودی" };
    lv_obj_t *bar = lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(bar);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(bar, PANEL_W, BAR_H);
    lv_obj_set_pos(bar, 0, PANEL_H);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x243447), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    for (int i = 0; i < 4; ++i) {
        lv_obj_t *b = lv_button_create(bar);
        lv_obj_remove_style_all(b);
        lv_obj_set_size(b, 179, 46);
        lv_obj_set_pos(b, 24 + i*191, 15);
        lv_obj_set_style_radius(b, 11, 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(b, lv_color_hex(i == 3 ? 0xf5c875 : 0x354c65), 0);
        lv_obj_set_style_text_color(b, lv_color_hex(i == 3 ? 0x342812 : 0xe7f0ff), 0);
        lv_obj_set_style_bg_color(b, lv_color_hex(0x985045), LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(b, lv_color_hex(0x5886b5), LV_STATE_PRESSED);
        if (i < 3) lv_obj_add_flag(b, LV_OBJ_FLAG_CHECKABLE);
        lv_obj_t *txt = lv_label_create(b);
        lv_obj_set_style_base_dir(txt, LV_BASE_DIR_RTL, 0);
        lv_label_set_text(txt, names[i]);
        lv_obj_center(txt);
        lv_obj_add_event_cb(b, lab_event, i == 3 ? LV_EVENT_CLICKED : LV_EVENT_VALUE_CHANGED, &ids[i]);
    }
}
