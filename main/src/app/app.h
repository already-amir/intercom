#ifndef APP_H
#define APP_H

#include <stdint.h>
#include <stdbool.h>


typedef enum {
    APP_LOCK_READY,
    APP_LOCK_PENDING,
    APP_LOCK_ACTIVE,
    APP_LOCK_ERROR,
    APP_LOCK_UNKNOWN

}app_lock_status_t;
app_lock_status_t app_lock_status;

typedef enum{
    APP_RESULT_OK,
    APP_RESULT_BUSY,
    APP_RESULT_DENIED,
    APP_RESULT_ERROR
}app_result_t;
app_result_t app_result;

typedef struct {
    app_lock_status_t lock_status;
    bool unlock_enabled;

    // to dooo

    //call_status
    //camera_status
    //door_status
    //network_status
    //volume
    //brightness


}app_view_t;
app_view_t app_view;

int app_init(void);

void app_process(uint32_t now_ms);

app_result_t app_request_unlock(void);

app_view_t app_get_view(void);





#endif