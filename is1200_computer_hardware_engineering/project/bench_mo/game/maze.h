#ifndef MAZE_H
#define MAZE_H

#include <stdint.h>

#define MAZE_ROOM_MIN 2
#define MAZE_ROOM_MAX 4

typedef uint8_t maze_dir;
#define MAZE_DIR_N ((maze_dir)0)
#define MAZE_DIR_E ((maze_dir)1)
#define MAZE_DIR_S ((maze_dir)2)
#define MAZE_DIR_W ((maze_dir)3)
#define MAZE_NO_DIR ((maze_dir)0xff)

static const int8_t MAZE_DX[4] = {0, 1, 0, -1};
static const int8_t MAZE_DY[4] = {-1, 0, 1, 0};

typedef struct maze_pos {
    uint8_t x;
    uint8_t y;
} maze_pos;

typedef struct maze_vector_seg {
    uint8_t x;
    uint8_t y;
    uint8_t len;
    maze_dir dir;
} maze_vector_seg;

typedef struct maze_vector {
    const maze_vector_seg *segs; // wall segments
    const uint16_t *holes; // holes

    // cross product decomposition representation of rooms
    const uint8_t *room_x;
    const uint8_t *room_y;

    // lengths of the arrays
    int32_t nsegs;
    int32_t nholes;
    int32_t nroom_x;
    int32_t nroom_y;

    // maze start and goal position
    maze_pos start;
    maze_pos goal;
} maze_vector;

typedef uint8_t maze_cell;
#define MAZE_WALL_N ((maze_cell)0x01)
#define MAZE_WALL_E ((maze_cell)0x02)
#define MAZE_WALL_S ((maze_cell)0x04)
#define MAZE_WALL_W ((maze_cell)0x08)
#define MAZE_HOLE ((maze_cell)0x10)
#define MAZE_START ((maze_cell)0x20)
#define MAZE_GOAL ((maze_cell)0x40)

// room grid of maze representation
typedef struct maze_room_grid{
    uint8_t *x, *y;
    uint8_t x_length, y_length;
    uint8_t n_x, n_y;
} maze_room_grid;

// bitmap representation of maze
typedef struct maze_bitmap{
    maze_cell **cells;
    maze_room_grid rooms;
    maze_pos start, goal;
    uint8_t n_maze_rows, n_maze_cols;
} maze_bitmap;

void maze_init(maze_bitmap *maze, maze_cell **cells, uint8_t rows, uint8_t cols, uint8_t *room_x, uint8_t room_x_length, uint8_t *room_y, uint8_t room_y_length);
void maze_build(maze_bitmap *maze, const maze_vector *vector);
void maze_load_sample(maze_bitmap *maze);
int32_t maze_inside(const maze_bitmap *maze, int32_t x, int32_t y);
int32_t maze_wall_closed(const maze_bitmap *maze, int32_t x, int32_t y, maze_dir dir);
const maze_cell *maze_cell_at(const maze_bitmap *maze, int32_t x, int32_t y);
uint8_t maze_room_count_x(const maze_bitmap *maze);
uint8_t maze_room_count_y(const maze_bitmap *maze);
uint8_t maze_room_boundary_x(const maze_bitmap *maze, uint8_t i);
uint8_t maze_room_boundary_y(const maze_bitmap *maze, uint8_t i);
#endif
