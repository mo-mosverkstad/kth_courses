#ifndef BUTTON_H
#define BUTTON_H
#include <stdbool.h>

#define BUTTON_BASE 0x040000d0

void button_init(void);

// the level right now
bool button_down(void);

// If the button was pressed since last call.
// NOTE: has side-effect! call only once
bool button_pressed(void);

#endif
