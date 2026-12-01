#include <stdbool.h>
#include <stdint.h>

#include "../lib/dtekv-lib.h"
#include "driver/cpu.h"
#include "driver/sevenseg.h"
#include "driver/timer.h"
#include "driver/vga.h"
#include "game_core/render.h"
#include "input/input.h"
#include "system/system.h"

#define FRAME_HZ 30

static volatile bool ready_for_frame = false;

/*
 * The timer only marks the tick. Reading the joystick is a bit-banged I2C
 * transfer and painting a screen waits on buffer swaps, so neither belongs in an
 * interrupt handler: the loop below picks the tick up instead.
 */

/** Mark that we are ready to display the next frame */
static void on_timer_tick(void) {
    ready_for_frame = true;
}

int main(void) {
    vga_init();
    render_init();
    input_init();
    system_init();

    ready_for_frame = true;
    // Timer sets flag indicating that we are ready to recieve a frame
    // Rendering the frames directly inside the interupt would cuase too many issues.
    timer_start(CPU_HZ / FRAME_HZ, on_timer_tick);

    while (1) {
        if (ready_for_frame) {
            ready_for_frame = false;
            input_poll();
            system_frame_render();
        }
        system_loop();
#ifdef NO_EMULATOR_COMPAT
        cpu_idle_wfi();
#endif
    }

    return 0;
}

void handle_interrupt(uint32_t cause) {
    switch (cause) {
        case TIMER_INTERRUPT_CODE: {
            timer_on_interrupt();
        } break;
        default: {
            print("Recieved unrecognised interrupt: ");
            print_dec(cause);
            print("\n");
        } break;
    }
}
