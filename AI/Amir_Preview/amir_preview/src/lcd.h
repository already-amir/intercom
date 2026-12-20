#pragma once
#include "frame.h"
int lcd_open(void);
int lcd_show(const struct screen *s);
int lcd_close(void);
