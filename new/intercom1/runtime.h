#ifndef INTERCOM_RUNTIME_H
#define INTERCOM_RUNTIME_H
#include "intercom.h"
#include "camera.h"

bool runtime_start(void);
void runtime_step(void);
const App *runtime_model(void);
bool runtime_camera_online(void);
#endif
