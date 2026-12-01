#include "joystick.h"

#include "driver/i2c.h"
#include <stdbool.h>
#include <stdint.h>

#define MODULINO_JOYSTICK_ADDR 0x2C
#define JOYSTICK_CENTER 130
#define JOYSTICK_DEADZONE 12

// Written by: Philip
static inline int32_t apply_deadzone(int32_t val) {
    int32_t mag = (val < 0) ? -val : val;
    if (mag <= JOYSTICK_DEADZONE)
        return 0; // in deadzone
    int32_t scaled = ((mag - JOYSTICK_DEADZONE) * JOYSTICK_TILT_MAX)
        / (JOYSTICK_TILT_MAX - JOYSTICK_DEADZONE);
    return (val < 0) ? -scaled : scaled;
}

// Written by: Philip
bool joystick_init(const i2c_bus_s *bus) {
    return i2c_init(bus);
}

// Written by: Philip
bool joystick_poll(const i2c_bus_s *bus, joystick_data_s *state) {
    if (!i2c_start(bus))
        return false;

    if (!i2c_write_byte(bus, (MODULINO_JOYSTICK_ADDR << 1) | 1)) {
        i2c_stop(bus);
        return false;
    }

    (void)i2c_read_byte(bus, true); // id. useless to us
    uint8_t raw_x = i2c_read_byte(bus, true);
    uint8_t raw_y = i2c_read_byte(bus, true);
    uint8_t btn = i2c_read_byte(bus, false); // don't ack at the end
    i2c_stop(bus);

    state->x = apply_deadzone((int16_t)raw_x - JOYSTICK_CENTER);
    state->y = apply_deadzone((int16_t)raw_y - JOYSTICK_CENTER);
    state->pressed = (btn != 0);

    return true;
}
