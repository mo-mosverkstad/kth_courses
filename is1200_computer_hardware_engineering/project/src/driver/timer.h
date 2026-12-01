#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>

#define TIMER_BASE 0x04000020u
#define TIMER_INTERRUPT_CODE 16

void timer_start(uint32_t period, void (*on_tick)(void));
void timer_on_interrupt(void);
uint32_t timer_get_ticks(void);

#endif
