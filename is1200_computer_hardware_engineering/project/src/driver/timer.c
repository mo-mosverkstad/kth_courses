#include "timer.h"

#include <stdint.h>

typedef struct {
    volatile unsigned int status;
    volatile unsigned int control;
    volatile unsigned int period_l;
    volatile unsigned int period_h;
    volatile unsigned int snap_l;
    volatile unsigned int snap_h;
} timer_s;
volatile timer_s *TIMER = (volatile timer_s *)TIMER_BASE;

#define CT_TO 0b01  // Timeout bit set to 1 when timer reaches 0
#define CT_RUN 0b10 // 1 when the timer is running, 0 if not (readonly)

#define CT_ITO 0b0001   // if we should interupt when timed out
#define CT_CONT 0b0010  // continuous
#define CT_START 0b0100 // starts the timer
#define CT_STOP 0b1000  // stops the timer

static void (*tick_fn)(void);
static volatile uint32_t tick_count = 0;

// Written by: Philip and Mo
void timer_start(uint32_t period, void (*on_tick)(void)) {
    // adjust input for actual period being one cycle more than what
    // the timer is set to, becasue the counter is 0 for a cycle
    period -= 1u;

    // Reset
    tick_count = 0;
    TIMER->control = CT_STOP; // First ensure it stops running
    TIMER->status = 0;        // Clear any existing timeout event
    // Set the new period
    TIMER->period_l = period & 0xffffu;
    TIMER->period_h = (period >> 16) & 0xffffu;
    // Interrupt setup and start
    tick_fn = on_tick;
    __asm__ volatile("csrs mie, %0 # timer_start // timer interrupts"
                     :
                     : "I"(TIMER_INTERRUPT_CODE));
    __asm__ volatile("csrs mstatus, 3 # timer_start // enable interrupts");
    TIMER->control = CT_ITO | CT_CONT | CT_START;
}

/// Function
// Written by: Philip and Mo
void timer_on_interrupt(void) {
    // Clear TO to prevent trigering again for the same timeout
    TIMER->status = 0;
    tick_count++;
    if (tick_fn != 0)
        tick_fn();
}

// Written by: Philip and Mo
uint32_t timer_get_ticks(void) {
    return tick_count;
}
