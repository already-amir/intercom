#include "door.h"
#include "hal/relay.h"

#define UNLOCK_TIME_MS 1000u

static lock_state_t state = LOCK_ERROR;
static uint32_t start_time = 0;


int lock_init(void)
{
    if (relay_init(0) < 0)
    {
        state = LOCK_ERROR;
        return -1;
    }
    state = LOCK_IDLE;
    return 0;
}

int lock_request_unlock(void)
{
    if (state == LOCK_IDLE)
    {
        state = LOCK_REQUESTED;
        return 0;
    }
    else if (state == LOCK_ACTIVE)
    {
        return 1;
    }
    
    return -1;
    


}

int lock_process(uint32_t ms)
{

    switch (state)
    {
    case LOCK_IDLE:
        
        break;


    case LOCK_REQUESTED:
        if (relay_on_off(1) >= 0)
        {
            start_time = ms;
            state = LOCK_ACTIVE;
        }
        else
        {
            state = LOCK_ERROR;
            
        }
        break;

    case LOCK_ACTIVE:
        if (ms - start_time >= UNLOCK_TIME_MS)
        {
            if (relay_on_off(0) >= 0)
            {
                state = LOCK_IDLE;
            }
            else
            {
                state = LOCK_ERROR;
                
            }
        }
        break;

    case LOCK_ERROR:
        state = LOCK_ERROR;
        break;

    default:
        break;
    }

    if(state==LOCK_ERROR){
        return -1;
    }

    return 0;
}

lock_state_t lock_get_state(void)
{
    return state;
}
