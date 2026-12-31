#include "home_screen.h"
#include <stdio.h>
#include "app/door.h"
static void unlock_event_cb(lv_event_t *e)
{
    lv_obj_t *p = lv_event_get_user_data(e);
    lv_label_set_text(p, "unlock Requested");
    lock_request_unlock();
}

void home_screen_create(lv_obj_t *parent)
{

    lv_obj_t *text = lv_label_create(parent);
    lv_label_set_text(text, "Intercom");
    lv_obj_align(text, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t *status = lv_label_create(parent);
    lv_label_set_text(status, "Ready");
    lv_obj_center(status);

    lv_obj_t *button = lv_button_create(parent);
    lv_obj_align(button, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_obj_set_size(button, 180, 60);

    lv_obj_t *text1 = lv_label_create(button);
    lv_label_set_text(text1, "Unlock");
    lv_obj_center(text1);

    lv_obj_add_event_cb(button, unlock_event_cb, LV_EVENT_CLICKED, status);
}