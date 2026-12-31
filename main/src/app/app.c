#include "app.h"
#include "door.h"


int app_init(void){
    if (lock_init() != 0)
    {
        return 1;
    }
}

void app_process(uint32_t now_ms){
    lock_process(now_ms);

}

app_result_t app_request_unlock(void){
    lock_state_t state=lock_get_state();
    switch (state)
    {
    case LOCK_IDLE:
        if(lock_request_unlock()!=0){
            return APP_RESULT_OK;
        }
        else{
            return APP_RESULT_ERROR;
        }
        

    case LOCK_REQUESTED:
        return APP_RESULT_BUSY;
        
    case LOCK_ACTIVE:
        return APP_RESULT_BUSY;

    case LOCK_ERROR:
        return APP_RESULT_ERROR;
    
    default:
        return APP_RESULT_ERROR;
    }
}

app_view_t app_get_view(void)
{

    

    app_view_t view;
    lock_state_t state = lock_get_state();

    app_lock_status_t app_state;
    bool unlock_enabled;

    switch (state)
    {
    case LOCK_IDLE:
        app_state=APP_LOCK_READY;
        unlock_enabled=true;
        break;
        

    case LOCK_REQUESTED:
        app_state=APP_LOCK_PENDING;
        unlock_enabled=false;
        break;
        
    case LOCK_ACTIVE:
        app_state=APP_LOCK_ACTIVE;
        unlock_enabled=false;
        break;

    case LOCK_ERROR:
        app_state=APP_LOCK_ERROR;
        unlock_enabled=false;
        break;
    
    default:
        app_state=APP_LOCK_UNKNOWN;
        unlock_enabled=false;
        break;
    }

    return view;
}
