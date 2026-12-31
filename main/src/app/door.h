#ifndef DOOR_H
#define DOOR_H

#include <stdint.h>

typedef enum {
    LOCK_IDLE,
    LOCK_REQUESTED,
    LOCK_ACTIVE,
    LOCK_ERROR
} lock_state_t;


int lock_init(void);
int lock_request_unlock(void);
int lock_process(uint32_t ms);

lock_state_t lock_get_state(void);


#endif