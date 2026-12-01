#ifndef SWITCHES_H
#define SWITCHES_H
#include <stdint.h>

#define SWITCH_BASE 0x04000010u

#define SWITCH_ON(v, n) (((v) >> (n)) & 1u)

// every switch in one read than reading it once per switch
uint32_t switch_read(void);

#endif
