#include "input/input.h"

#include "driver/button.h"
#include "driver/switches.h"
#include <stdbool.h>

#ifndef INPUT_NO_JOYSTICK
    #include "../lib/dtekv-lib.h"
    #include "common.h"
    #include "driver/i2c.h"
    #include "driver/joystick.h"

/* the two GPIO lines the joystick's I2C bus runs on */
static const i2c_bus_s joystick_bus = {
    .scl_pin = 0,
    .sda_pin = 1,
};
// keep track of if the warning line has already been printed to avoid spam
static bool joystick_warned = false;
static bool joystick_up = false;
static bool joystick_was_pressed = false;
#endif

// vim's hjkl behavior but for switches where 3=h, 2=j, 1=k, 0=l
enum {
    SWITCH_TILT_W = 3,
    SWITCH_TILT_E = 0,
    SWITCH_TILT_N = 1,
    SWITCH_TILT_S = 2,
    SWITCH_AUTO = 9, // hand the ball to the solver
};

static input_data_s input_sample = { 0 };

// Written by: Philip and Mo
void input_init(void) {
    button_init();
#ifndef INPUT_NO_JOYSTICK
    joystick_warned = false;
    joystick_was_pressed = false;
    joystick_up = joystick_init(&joystick_bus);
    print(
        joystick_up ? "Joystick initialised.\n"
                    : "Joystick did not respond on startup.\n"
    );
#endif
}

// Written by: Philip and Mo
static void apply_board(input_data_s *data) {
    uint32_t sw = switch_read();

    data->confirm |= button_pressed();
    data->autosolve |= SWITCH_ON(sw, SWITCH_AUTO);
    data->nr_binary = sw; // inerpret switch state as a number

    data->tilt_x = 0;
    data->tilt_y = 0;
    if (SWITCH_ON(sw, SWITCH_TILT_W))
        data->tilt_x -= INPUT_TILT_MAX;
    if (SWITCH_ON(sw, SWITCH_TILT_E))
        data->tilt_x += INPUT_TILT_MAX;
    if (SWITCH_ON(sw, SWITCH_TILT_N))
        data->tilt_y -= INPUT_TILT_MAX;
    if (SWITCH_ON(sw, SWITCH_TILT_S))
        data->tilt_y += INPUT_TILT_MAX;
}

#ifndef INPUT_NO_JOYSTICK
// Written by: Philip and Mo
static bool apply_joystick(input_data_s *data) {
    if (!joystick_up)
        return false;

    joystick_data_s stick_state;
    if (!joystick_poll(&joystick_bus, &stick_state)) {
        if (!joystick_warned) {
            print("Unable to communicate with joystick.\n");
            joystick_warned = true;
        }
        return false;
    }
    joystick_warned = false;

    // flip x so that stick right is screen right
    data->tilt_x = clamp_i32(
        -stick_state.x * INPUT_TILT_MAX / JOYSTICK_TILT_MAX,
        -INPUT_TILT_MAX,
        INPUT_TILT_MAX
    );
    data->tilt_y = clamp_i32(
        stick_state.y * INPUT_TILT_MAX / JOYSTICK_TILT_MAX,
        -INPUT_TILT_MAX,
        INPUT_TILT_MAX
    );
    bool just_pressed = stick_state.pressed && !joystick_was_pressed;
    joystick_was_pressed = stick_state.pressed;
    data->confirm |= just_pressed;
    return true;
}
#endif

// Written by: Philip and Mo
void input_poll(void) {
    input_data_s new_sample = { 0 };

    apply_board(&new_sample);
#ifndef INPUT_NO_JOYSTICK
    // Joystick has higher priority
    apply_joystick(&new_sample);
#endif

    input_sample = new_sample;
}

// Written by: Philip and Mo
const input_data_s *input_get(void) {
    return &input_sample;
}
