#ifndef MAZE_BITMAP_H
#define MAZE_BITMAP_H

#include "maze_types.h"
#include "maze_vector.h"
#include <stdint.h>

/*
 * Maze cell type
 * Bit 7 (MSB): is_goal
 * Bit 6: is_start
 * Bit 5: is_hole,
 * Bit 4: has_west_wall, bit 3: has_south_wall, ..., Bit 0 (LSB): has_north_wall
 * a bit of 1 means presense, 0 means absense
 */
typedef uint8_t maze_cell;

typedef enum {
    MAZE_WALL_N = 0x01,
    MAZE_WALL_E = 0x02,
    MAZE_WALL_S = 0x04,
    MAZE_WALL_W = 0x08,
    MAZE_HOLE = 0x10,
    MAZE_START = 0x20,
    MAZE_GOAL = 0x40,
} maze_cell_flag_e;

/*
 * Maze room grid
 */
typedef struct maze_room_grid {
    uint8_t *x;
    uint8_t *y;

    uint8_t x_length;
    uint8_t y_length;

    uint8_t n_x;
    uint8_t n_y;
} maze_room_grid;

/*
 * A bitmap representation of maze grid
 */
typedef struct maze_bitmap {
    maze_cell **cells;
    maze_room_grid rooms;

    maze_pos start;
    maze_pos goal;

    uint8_t n_maze_rows;
    uint8_t n_maze_cols;
} maze_bitmap_s;

/*
 * Initalize bitmap maze, return value in maze_bitmap* maze address
 */
void create_maze_bitmap(
    maze_bitmap_s *maze,
    maze_cell **cells,
    uint8_t rows,
    uint8_t cols,
    uint8_t *room_x,
    uint8_t room_x_length,
    uint8_t *room_y,
    uint8_t room_y_length
);

/*
 * Convert a vectorized representation of maze into bitmap representation
 */
void maze_bitmap_from_maze_vector(
    maze_bitmap_s *maze,
    const maze_vector *vector
);

/*
 * Initialize a sample version of bitmap
 */
void maze_bitmap_load_sample(maze_bitmap_s *maze);

/*
 * Check if the maze grid position (x, y) is inside the bitmap maze
 */
int32_t maze_bitmap_inside(const maze_bitmap_s *maze, maze_pos pos);

/*
 * Check if the grid posiition (x, y) has a closed wall in given direction
 */
int32_t maze_bitmap_wall_closed(
    const maze_bitmap_s *maze,
    maze_pos pos,
    maze_dir dir
);

/*
 * Retrieve the cell data from the grid position (x, y)
 */
const maze_cell *maze_bitmap_cell_at(const maze_bitmap_s *maze, maze_pos pos);

/*
 * Counts how many rooms in x-direction (horizontally/column-wise)
 */
uint8_t maze_bitmap_room_count_x(const maze_bitmap_s *maze);

/*
 * Counts how many rooms in y-direction (vertically/row-wise)
 */
uint8_t maze_bitmap_room_count_y(const maze_bitmap_s *maze);

/*
 * Return the west boundary grid x-coordinate for room x-coordinate i
 */
uint8_t maze_bitmap_room_boundary_x(const maze_bitmap_s *maze, uint8_t i);

/*
 * Return the north boundary grid y-coordinate for room y-coordinate i
 */
uint8_t maze_bitmap_room_boundary_y(const maze_bitmap_s *maze, uint8_t i);

#endif