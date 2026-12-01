#ifndef CPU_H
#define CPU_H

#include <stdint.h>

/// Core clock frequency in Hz (30 MHz).
#define CPU_HZ 30000000u

/// Halts until an interrupt occurs (`wfi`).
// Written by: Philip and Mo
static inline void cpu_idle_wfi(void) {
    __asm__ volatile("wfi # cpu_idle");
}

/// Get the value of the hardware cycle counter (`mcycle`).
// Written by: Philip
static inline uint32_t cpu_get_cycle(void) {
    uint32_t cycle;
    __asm__ volatile("csrr %0, mcycle # cpu_get_cycle" : "=r"(cycle));
    return cycle;
}

/// Busy-wait for at least `us` microseconds.
// Written by: Philip
static inline void cpu_delay_us(uint32_t us) {
    uint32_t wait_cycles = us * (CPU_HZ / 1000000u);
    uint32_t start = cpu_get_cycle();

#ifndef NO_EMULATOR_COMPAT
    // Emulator does not implement cycle counting
    // so there we have to just count instructions
    uint32_t sample1 = cpu_get_cycle();
    uint32_t sample2 = cpu_get_cycle();
    if (sample1 != start || sample2 != sample1) {
#endif
        while ((cpu_get_cycle() - start) < wait_cycles)
            ;
#ifndef NO_EMULATOR_COMPAT
    } else {
        volatile uint32_t count = us * (CPU_HZ / (3 * 1000000u));
        while (count--)
            __asm__ volatile("");
    }
#endif
}

#endif
