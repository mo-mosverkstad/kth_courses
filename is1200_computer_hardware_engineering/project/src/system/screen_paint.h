#ifndef SCREEN_PAINT_H
#define SCREEN_PAINT_H

#include <stdint.h>

#include "system/screen_state.h"

/* what screen_paint_all() drives, once per pixel buffer */
typedef void (*screen_painter)(const screen_state_s *state, int32_t number);

/*
 * A static screen has to reach every pixel buffer, otherwise the display
 * alternates between the new picture and whatever was there before.
 */
void screen_paint_all(
    screen_painter paint,
    const screen_state_s *state,
    int32_t number
);

void screen_paint_cover(const screen_state_s *state, int32_t number);
void screen_paint_menu(const screen_state_s *state, int32_t number);
void screen_paint_width(const screen_state_s *state, int32_t number);
void screen_paint_height(const screen_state_s *state, int32_t number);
void screen_paint_board(const screen_state_s *state, int32_t number);

#endif
