.section .text
.align 2

.globl clear_counters
.globl read_counters

clear_counters:
    csrw mcycle, zero
    csrw mcycleh, zero
    csrw minstret, zero
    csrw minstreth, zero
    csrw mhpmcounter3, zero
    csrw mhpmcounter3h, zero
    csrw mhpmcounter4, zero
    csrw mhpmcounter4h, zero
    csrw mhpmcounter5, zero
    csrw mhpmcounter5h, zero
    csrw mhpmcounter6, zero
    csrw mhpmcounter6h, zero
    csrw mhpmcounter7, zero
    csrw mhpmcounter7h, zero
    csrw mhpmcounter8, zero
    csrw mhpmcounter8h, zero
    csrw mhpmcounter9, zero
    csrw mhpmcounter9h, zero
    jr ra
    
read_counters:
    csrr t0, mcycle
    sw   t0, 0(a0)
    csrr t0, minstret
    sw   t0, 4(a0)
    csrr t0, mhpmcounter3
    sw   t0, 8(a0)
    csrr t0, mhpmcounter4
    sw   t0, 12(a0)
    csrr t0, mhpmcounter5
    sw   t0, 16(a0)
    csrr t0, mhpmcounter6
    sw   t0, 20(a0)
    csrr t0, mhpmcounter7
    sw   t0, 24(a0)
    csrr t0, mhpmcounter8
    sw   t0, 28(a0)
    csrr t0, mhpmcounter9
    sw   t0, 32(a0)
    jr ra