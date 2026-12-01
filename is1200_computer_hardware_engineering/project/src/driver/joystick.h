#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "driver/i2c.h"
#include <stdbool.h>
#include <stdint.h>

#define JOYSTICK_I2C_BASE 0x40u

typedef struct joystick_data_s {
    int16_t x;    // -128 to +127 (center 0)
    int16_t y;    // -128 to +127 (center 0)
    bool pressed; // true if the stick is pressed down
} joystick_data_s;

#define JOYSTICK_TILT_MAX 128

bool joystick_init(const i2c_bus_s *bus);
bool joystick_poll(const i2c_bus_s *bus, joystick_data_s *state);

#endif
