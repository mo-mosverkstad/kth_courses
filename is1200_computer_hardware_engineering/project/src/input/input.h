#ifndef INPUT_H
#define INPUT_H

/**
 * Hardware-agnostic input (joystick, switches, button).
 * Define INPUT_NO_JOYSTICK to exclude joystick drivers.
 */

#include <stdbool.h>
#include <stdint.h>

#define INPUT_TILT_MAX 64 // Full deflection of one axis, either sign

// Data gathered from polling the current state of inputs
typedef struct input_data_s {
    // positive = right, negative = left
    int32_t tilt_x;
    // positive = up, negative = down
    int32_t tilt_y;
    // If the "confirm" action has been taken this frame, Safe to read multiple times per frame
    // Done by either clicking the (non-reset) button on the board or clicking the joystick
    bool confirm;
    // If auto-maze solving is enabled
    // The player is asking to be driven rather than to steer
    bool autosolve;
    // Switch flick states interpreted as bits in an unsigned integer
    uint32_t nr_binary;
} input_data_s;

// Initialise input hardware, should be called before polling inputs
void input_init(void);

// Update internal input state with new values by checking each input device.
// Should be called once each frame, Use `input_get()` to read the input state
// Since reading the joystick involves relatively slow I2C communication
void input_poll(void);

// Returns a reference to the last polled input data.
const input_data_s *input_get(void);

#endif
