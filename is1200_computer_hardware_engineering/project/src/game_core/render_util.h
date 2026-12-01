#ifndef RENDER_UTIL_H
#define RENDER_UTIL_H

#include "common.h"
#include <stdint.h>

#define RENDER_CELL_SIZE 6
#define RENDER_WALL_SIZE 2
#define RENDER_CELL_PITCH \
    8 // cell plus its wall, a power of two: cell <-> pixel is a shift

#define RENDER_BALL_RADIUS 2

// Top-left pixel of the board
typedef ivec2_s render_origin;

/// Pixel width of a board with this many columns
// Written by: Philip and Mo
static inline int32_t render_board_width(int32_t cols) {
    return cols * RENDER_CELL_PITCH + RENDER_WALL_SIZE;
}
/// Pixel height of a board with this many rows
// Written by: Philip and Mo
static inline int32_t render_board_height(int32_t rows) {
    return rows * RENDER_CELL_PITCH + RENDER_WALL_SIZE;
}

// Center pixel coordinate of a cell index along an axis
// Written by: Philip and Mo
static inline int32_t cell_to_center_px(int32_t cell) {
    return cell * RENDER_CELL_PITCH + RENDER_WALL_SIZE + RENDER_CELL_SIZE / 2;
}

// Sub-pixel (Q24.8) center coordinate of a cell index along an axis
// Written by: Philip and Mo
static inline fix24_8 cell_to_center_fp(int32_t cell) {
    return fp_from_int(cell_to_center_px(cell));
}

#endif
