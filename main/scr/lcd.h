#pragma once 
#include "frame.h"



int lcd_init(void);
int lcd_show(const struct screen *img);
int lcd_close(void);

int lcd_brightness(int value);