#include "gpio.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    volatile uint32_t data;           // Data register
    volatile uint32_t direction;      // 1 = output, 0 = input
    volatile uint32_t _interruptmask; // disabled on DTEK-V
    volatile uint32_t _edgecapture;   // disabled on DTEK-V
} gpio_reg_s;

#define GPIO_BANKS ((volatile gpio_reg_s *)GPIO_BASE)

// TODO: verify that these get inlined with LTO

// Written by: Philip
void gpio_set_dir(uint8_t pin, gpio_dir_s dir) {
    if (pin > 35)
        return;
    volatile uint32_t *reg = &GPIO_BANKS[pin >> 5].direction;
    uint32_t mask = 1U << (pin & 31);
    if (dir == GPIO_DIR_OUTPUT)
        *reg |= mask;
    else
        *reg &= ~mask;
}

// Written by: Philip
void gpio_write(uint8_t pin, bool high) {
    if (pin > 35)
        return;
    volatile uint32_t *reg = &GPIO_BANKS[pin >> 5].data;
    uint32_t mask = 1U << (pin & 31);
    if (high)
        *reg |= mask;
    else
        *reg &= ~mask;
}

// Written by: Philip
bool gpio_read(uint8_t pin) {
    if (pin > 35)
        return false;
    volatile uint32_t *reg = &GPIO_BANKS[pin >> 5].data;
    uint32_t mask = 1U << (pin & 31);
    return (*reg & mask) != 0;
}
