#ifndef MAX30102_H
#define MAX30102_H

#include <stdint.h>
#include "pico/stdlib.h"

extern uint32_t sample;
extern volatile uint32_t heart_rate;

void init_i2c();
void max30102_init();
void max30102_read_red();
void timer_irq();

#endif

