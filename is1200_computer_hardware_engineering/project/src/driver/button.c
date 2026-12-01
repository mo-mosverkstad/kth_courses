#include "button.h"
#include <stdint.h>

#define BUTTON ((volatile uint32_t *)BUTTON_BASE)

#define B_DATA 0x00

#define CB_VALID 0x1u

static bool was_down;

// Written by: Philip and Mo
void button_init(void) {
    was_down = (bool)(BUTTON[B_DATA] & CB_VALID);
}

// Written by: Philip and Mo
bool button_down(void) {
    return (bool)(BUTTON[B_DATA] & CB_VALID);
}

// Written by: Philip and Mo
bool button_pressed(void) {
    bool now = button_down();
    bool rising_edge = now && !was_down;
    was_down = now;
    return rising_edge;
}
