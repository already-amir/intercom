#ifndef INTERCOM_SIM_H
#define INTERCOM_SIM_H
#include "camera.h"
#include <stdbool.h>

void sim_ring(void);
void sim_set_lock_fault(bool fault);
void sim_set_contact_missing(bool missing);
bool sim_door_open(void);
void sim_camera_disconnect(bool offline);
bool sim_video_init(void);
bool sim_has_video(void);
void scene_render(Frame *dst, uint32_t now, bool door_open);
#endif
