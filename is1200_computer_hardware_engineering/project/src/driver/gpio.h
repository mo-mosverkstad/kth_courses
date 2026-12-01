#ifndef GPIO_H
#define GPIO_H
#include <stdbool.h>
#include <stdint.h>

#define GPIO_BASE 0x040000e0

typedef enum { GPIO_DIR_INPUT = 0, GPIO_DIR_OUTPUT = 1 } gpio_dir_s;

// Set if the pin is in Input or Output mode.
void gpio_set_dir(uint8_t pin, gpio_dir_s direction);
// Set high or low on the pin
void gpio_write(uint8_t pin, bool high);
// Read high or low from the pin
bool gpio_read(uint8_t pin);

#endif
