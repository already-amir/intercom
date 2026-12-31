#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>
#include <stdint.h>

bool platform_init(void);

void platform_delay_ms(uint32_t ms);

#endif