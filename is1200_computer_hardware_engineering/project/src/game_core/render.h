#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>

#include "game_core/render_util.h"
#include "maze/maze_bitmap.h"
#include "maze/maze_types.h"

void render_init(void);

// where a board of this size has to start to sit in the middle of the screen
render_origin render_center(int32_t cols, int32_t rows);

void render_board(const maze_bitmap_s *maze, render_origin org);

// redraw every block a pixel rectangle touches
void render_board_rect(
    const maze_bitmap_s *maze,
    render_origin org,
    irect_s area
);

/// Draw the ball at board-relative pixel coordinates
void render_ball(render_origin org, ivec2_s board_px);

#endif
