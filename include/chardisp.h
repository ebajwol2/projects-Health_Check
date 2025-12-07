#ifndef CHARDISP_H
#define CHARDISP_H

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"

void init_chardisp_pins();
void cd_init();
void cd_display1(const char *str);
void cd_display2(const char *str);

#endif

