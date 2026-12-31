#include "home_screen.h"


typedef struct
{

    lv_obj_t *title_label;
    lv_obj_t *status_label;
    lv_obj_t *unlock_button;
    lv_obj_t *unlock_label;

    app_view_t last_view;
    bool rendered;

} home_screen_t;

static home_screen_t home;



static void unlock_event_cb(lv_event_t *e)
{
    (void)e;
    app_request_unlock();
}

void home_screen_create(lv_obj_t *parent)
{
    home.rendered=false;

    home.title_label = lv_label_create(parent);
    lv_label_set_text(home.title_label, "Intercom");
    lv_obj_align(home.title_label, LV_ALIGN_TOP_MID, 0, 20);

    home.status_label = lv_label_create(parent);
    
    lv_obj_center(home.status_label);

    home.unlock_button = lv_button_create(parent);
    lv_obj_align(home.unlock_button, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_obj_set_size(home.unlock_button, 180, 60);

    home.unlock_label = lv_label_create(home.unlock_button);
    
    lv_obj_center(home.unlock_label);
    lv_label_set_text(home.unlock_label, "Unlock");
    lv_obj_add_event_cb(home.unlock_button, unlock_event_cb, LV_EVENT_CLICKED, NULL);
}

void home_screen_render(const app_view_t *view)
{
    if (home.rendered &&
        home.last_view.lock_status == view->lock_status &&
        home.last_view.unlock_enabled == view->unlock_enabled)
    {
        return;
    }

    const char *status_text;

    switch (view->lock_status)
    {
    case APP_LOCK_READY:
        status_text = "Ready";
        break;

    case APP_LOCK_PENDING:
        status_text = "Unlock requested";
        break;

    case APP_LOCK_ACTIVE:
        status_text = "Unlock pulse active";
        break;

    case APP_LOCK_ERROR:
        status_text = "Lock error";
        break;

    case APP_LOCK_UNKNOWN:
    default:
        status_text = "Unknown state";
        break;
    }

    lv_obj_set_state(
        home.unlock_button,
        LV_STATE_DISABLED,
        !view->unlock_enabled
    );

    lv_label_set_text(home.status_label, status_text);

    home.last_view = *view;
    home.rendered = true;
}
