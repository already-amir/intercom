#ifndef INTERCOM_UI_H
#define INTERCOM_UI_H

#include "intercom.h"
#include "camera.h"

void ui_create(App *model, const char *mode, const Frame *buffer);
void ui_render(uint32_t now, FrameStatus camera);

#endif
