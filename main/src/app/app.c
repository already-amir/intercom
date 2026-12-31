#include "app.h"
#include "door.h"


int app_init(void){
   
    return lock_init();
}

void app_process(uint32_t now_ms){
    lock_process(now_ms);

}

    app_result_t app_request_unlock(void){
    
    switch (lock_get_state())
    {
    case LOCK_IDLE:
        if(lock_request_unlock()==0){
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
    app_view_t view = {
        .lock_status = APP_LOCK_UNKNOWN,
        .unlock_enabled = false
    };

    switch (lock_get_state())
    {
    case LOCK_IDLE:
        view.lock_status = APP_LOCK_READY;
        view.unlock_enabled = true;
        break;

    case LOCK_REQUESTED:
        view.lock_status = APP_LOCK_PENDING;
        break;

    case LOCK_ACTIVE:
        view.lock_status = APP_LOCK_ACTIVE;
        break;

    case LOCK_ERROR:
        view.lock_status = APP_LOCK_ERROR;
        break;

    default:
        break;
    }

    return view;
}