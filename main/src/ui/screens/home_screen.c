#include "home_screen.h"
#include "app/door.h"

typedef struct
{

    lv_obj_t *title_label;
    lv_obj_t *status_label;
    lv_obj_t *unlock_button;
    lv_obj_t *unlock_label;

    lock_state_t last_lock_state;
    bool rendered;

} home_screen_t;

static home_screen_t home;



static void unlock_event_cb(lv_event_t *e)
{
    (void)e;
    lock_request_unlock();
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

void home_screen_render(lock_state_t state)
{

    if (home.rendered && home.last_lock_state==state){
        
        return;
    }


    bool button_disabled;
    const char *status_text;

    switch (state)
    {
    case LOCK_IDLE:
        status_text = "Ready";
        button_disabled = false;
        break;
    case LOCK_REQUESTED:
        status_text = "Unlock requested";
        button_disabled = true;
        break;
    case LOCK_ACTIVE:
        status_text = "Unlock pulse active";
        button_disabled = true;
        break;
    case LOCK_ERROR:
        status_text = "Lock error";
        button_disabled = true;
        break;

    default:
        status_text = "Unknown state";
        button_disabled = true;
        break;
    }

    lv_obj_set_state(home.unlock_button,LV_STATE_DISABLED,button_disabled);
    lv_label_set_text(home.status_label, status_text);
    
    home.last_lock_state=state;
    home.rendered=true;
    
}
