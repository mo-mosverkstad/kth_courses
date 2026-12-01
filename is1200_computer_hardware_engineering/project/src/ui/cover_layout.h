/*
 * The splash screen with the VGA bring-up test picture and bouncing ball
 */

#ifndef COVER_LAYOUT_H
#define COVER_LAYOUT_H
#include <stdint.h>

/*
 * The ball that bounces across the splash screen. Held by the caller, so this
 * module keeps no state of its own.
 */
typedef struct cover_ball {
    int32_t x;
    int32_t y;
    int32_t dx;
    int32_t dy;
} cover_ball_s;

void cover_layout_render(void);
void cover_ball_init(cover_ball_s *ball);
void cover_layout_frame(cover_ball_s *ball);

#endif
