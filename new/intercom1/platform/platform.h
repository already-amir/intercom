#ifndef INTERCOM_PLATFORM_H
#define INTERCOM_PLATFORM_H
#include <stdbool.h>
#include <stdint.h>

bool platform_open(void);
void platform_controls(void);
void platform_sleep(uint32_t ms);
const char *platform_label(void);
#endif
