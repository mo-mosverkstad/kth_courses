#include "switches.h"

#include <stdint.h>

#define SWITCH ((volatile uint32_t *)SWITCH_BASE)

#define S_DATA 0x00

#define CS_VALID_MASK 0x3ffu // only the low 10 bits correspond to switches

// Written by: Philip and Mo
uint32_t switch_read(void) {
    return SWITCH[S_DATA] & CS_VALID_MASK;
}
