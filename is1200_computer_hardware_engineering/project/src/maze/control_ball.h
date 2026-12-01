#ifndef CONTROL_BALL_H
#define CONTROL_BALL_H

#include "common.h"
#include "maze/maze_bitmap.h"
#include "maze/maze_types.h"

// frames resting on the goal before it counts as won
#define CONTROL_BALL_DWELL 15

// Where the ball is and where it is heading. Every function below takes this
// explicitly, so the module keeps no state of its own and two balls could be
// driven at once.
typedef struct control_ball_s {
    fix24_8 pos_x; // subpixel board-relative X
    fix24_8 pos_y; // subpixel board-relative Y
    fix24_8 vel_x; // subpixel velocity per frame
    fix24_8 vel_y; // subpixel velocity per frame
    int32_t dwell; // frames spent resting on the goal
} control_ball_s;

// put the ball on the start cell of this maze
void control_ball_init(control_ball_s *ball, const maze_bitmap_s *maze);

// advance one frame under acceleration from tilt
void control_ball_step(
    control_ball_s *ball,
    const maze_bitmap_s *maze,
    int32_t tilt_x,
    int32_t tilt_y
);

// advance one frame with a direct desired velocity (Q24.8 units per frame)
void control_ball_step_velocity(
    control_ball_s *ball,
    const maze_bitmap_s *maze,
    fix24_8 vel_x,
    fix24_8 vel_y
);

// board subpixel X coordinate (Q24.8)
fix24_8 control_ball_pos_x(const control_ball_s *ball);
// board subpixel Y coordinate (Q24.8)
fix24_8 control_ball_pos_y(const control_ball_s *ball);

// board pixel coordinate for rendering
ivec2_s control_ball_pixel(const control_ball_s *ball);

// current cell coordinate the ball is inside
maze_pos control_ball_cell(const control_ball_s *ball);

// collision with hole
int32_t control_ball_hole_collision(
    const control_ball_s *ball,
    const maze_bitmap_s *maze
);

// has rested on the goal long enough
int32_t control_ball_completed(const control_ball_s *ball);

#endif
