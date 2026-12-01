#ifndef SYSTEM_H
#define SYSTEM_H

/*
 * The screen flow: cover, menu, board size, play. It reads the player through
 * input.h and never names a device, so it cannot tell a switch from a joystick.
 */

/* build the first screen; call once the display and input are up */
void system_init(void);

/* one display frame; driven from the main loop, not the timer handler */
void system_frame_render(void);

/* the work a frame cannot afford: generating a board and repainting every buffer */
void system_loop(void);

#endif
