#ifndef BENCH_H
#define BENCH_H

#include <stdint.h>

typedef struct bench_counters_s {
    // mcycle       : Counts the number of clock cycles that elapsed
    uint32_t cycle;
    // minstret     : Counts the number of instructions that have been retired
    uint32_t instret;
    // mhpmcounter3 : Counts the number of memory instructions that have been retired
    uint32_t mem_instr;
    // mhpmcounter4 : Counts the number of times an instruction-fetch resulted in a I-cache miss
    uint32_t icache_miss;
    // mhpmcounter5 : Counts the number of times an memory operation resulted in a D-cache miss
    uint32_t dcache_miss;
    // mhpmcounter6 : Counts the number of stalls the CPU experienced due to I-cache misses
    uint32_t icache_stall;
    // mhpmcounter7 : Counts the number of stalls the CPU experienced due to D-cache misses
    uint32_t dcache_stall;
    // mhpmcounter8 : Counts the number of stalls that the CPU experienced due to data hazards that could not be solved by forwarding
    uint32_t hazard_stall;
    // mhpmcounter9 : Counts the number of stalls that the CPU experienced due to expensive ALU operations
    uint32_t alu_stall;
} bench_counters_s;

// Reset all performance counters to 0 (lower 32b only)
static inline void bench_cnt_clear(void) {
    __asm__ volatile(
        "csrw mhpmcounter3, x0 # bench_cnt_clear // start"
    ); // x0 = zero reg
    __asm__ volatile("csrw mhpmcounter4, x0");
    __asm__ volatile("csrw mhpmcounter5, x0");
    __asm__ volatile("csrw mhpmcounter6, x0");
    __asm__ volatile("csrw mhpmcounter7, x0");
    __asm__ volatile("csrw mhpmcounter8, x0");
    __asm__ volatile("csrw mhpmcounter9, x0");
    // Clear cycle counter last
    __asm__ volatile("csrw minstret, x0");
    __asm__ volatile("csrw mcycle, x0 # bench_cnt_clear // end");
}

// Read the value of all performance counters (lower 32b only)
static inline void bench_cnt_read(bench_counters_s *out) {
    // Read cycle counter first
    __asm__ volatile("csrr %0, mcycle # bench_cnt_read // start"
                     : "=r"(out->cycle));
    __asm__ volatile("csrr %0, minstret" : "=r"(out->instret));
    __asm__ volatile("csrr %0, mhpmcounter3" : "=r"(out->mem_instr));
    __asm__ volatile("csrr %0, mhpmcounter4" : "=r"(out->icache_miss));
    __asm__ volatile("csrr %0, mhpmcounter5" : "=r"(out->dcache_miss));
    __asm__ volatile("csrr %0, mhpmcounter6" : "=r"(out->icache_stall));
    __asm__ volatile("csrr %0, mhpmcounter7" : "=r"(out->dcache_stall));
    __asm__ volatile("csrr %0, mhpmcounter8" : "=r"(out->hazard_stall));
    __asm__ volatile("csrr %0, mhpmcounter9 # bench_cnt_read // end"
                     : "=r"(out->alu_stall));
}

void bench_csv_header(void);

void bench_csv_row(
    const char *label,
    const char *size_desc,
    const bench_counters_s *c
);

#endif
