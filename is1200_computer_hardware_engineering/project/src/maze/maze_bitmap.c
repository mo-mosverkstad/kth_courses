#include "maze/maze.h"

#include <stdint.h>

#include "maze/maze_bitmap.h"
#include "maze/maze_sample.h"
#include "maze/maze_types.h"
#include "maze/maze_vector.h"

// Written by: Philip and Mo
void create_maze_bitmap(
    maze_bitmap_s *maze,
    maze_cell **cells,
    uint8_t rows,
    uint8_t cols,
    uint8_t *room_x,
    uint8_t room_x_length,
    uint8_t *room_y,
    uint8_t room_y_length
) {
    maze->cells = cells;
    maze->n_maze_rows = rows;
    maze->n_maze_cols = cols;
    maze->rooms.x = room_x;
    maze->rooms.y = room_y;
    maze->rooms.x_length = room_x_length;
    maze->rooms.y_length = room_y_length;
    maze->rooms.n_x = 0;
    maze->rooms.n_y = 0;
}

// Written by: Philip and Mo
int32_t maze_bitmap_inside(const maze_bitmap_s *maze, maze_pos pos) {
    return pos.x < maze->n_maze_cols && pos.y < maze->n_maze_rows;
}

// Written by: Philip and Mo
static void wall_close(maze_bitmap_s *maze, maze_pos pos, maze_dir dir) {
    maze_pos next;
    if (!maze_bitmap_inside(maze, pos))
        return;
    next = maze_pos_at(pos.x + MAZE_DX[dir], pos.y + MAZE_DY[dir]);
    maze->cells[pos.y][pos.x] |= (uint8_t)(1u << dir);
    if (maze_bitmap_inside(maze, next))
        maze->cells[next.y][next.x] |= (uint8_t)(1u << (dir ^ 2));
}

// Written by: Philip and Mo
void maze_bitmap_from_maze_vector(
    maze_bitmap_s *maze,
    const maze_vector *vector
) {
    int32_t x, y, i, k;

    const uint8_t n_maze_rows = maze->n_maze_rows;
    const uint8_t n_maze_cols = maze->n_maze_cols;

    // clean the maze first
    for (y = 0; y < n_maze_rows; y++)
        for (x = 0; x < n_maze_cols; x++)
            maze->cells[y][x] = 0;

    // Seal borders
    for (x = 0; x < n_maze_cols; x++) {
        wall_close(maze, maze_pos_at(x, 0), MAZE_DIR_N);
        wall_close(maze, maze_pos_at(x, n_maze_rows - 1), MAZE_DIR_S);
    }
    for (y = 0; y < n_maze_rows; y++) {
        wall_close(maze, maze_pos_at(0, y), MAZE_DIR_W);
        wall_close(maze, maze_pos_at(n_maze_cols - 1, y), MAZE_DIR_E);
    }

    // Rasterise the vector wall runs
    for (i = 0; i < vector->nsegs; i++) {
        const maze_vector_seg *seg = &vector->segs[i];
        for (k = 0; k < seg->len; k++) {
            if (seg->dir == MAZE_DIR_E) {
                wall_close(
                    maze,
                    maze_pos_at(seg->pos.x, seg->pos.y + k),
                    MAZE_DIR_E
                );
            } else if (seg->dir == MAZE_DIR_S) {
                wall_close(
                    maze,
                    maze_pos_at(seg->pos.x + k, seg->pos.y),
                    MAZE_DIR_S
                );
            }
        }
    }

    // mark holes
    for (i = 0; i < vector->nholes; i++) {
        maze_pos p = vector->holes[i];
        if (maze_bitmap_inside(maze, p))
            maze->cells[p.y][p.x] |= MAZE_HOLE;
    }

    // mark endpoints
    maze->start = vector->start;
    maze->goal = vector->goal;
    maze->cells[maze->start.y][maze->start.x] |= MAZE_START;
    maze->cells[maze->goal.y][maze->goal.x] |= MAZE_GOAL;

    // Copy the room lattice into the runtime maze.
    maze->rooms.n_x = (vector->nroom_x >= maze->rooms.x_length)
        ? maze->rooms.x_length - 1
        : (uint8_t)vector->nroom_x;
    maze->rooms.n_y = (vector->nroom_y >= maze->rooms.y_length)
        ? maze->rooms.y_length - 1
        : (uint8_t)vector->nroom_y;

    for (i = 0; i <= maze->rooms.n_x; i++)
        maze->rooms.x[i] = vector->room_x[i];
    for (i = 0; i <= maze->rooms.n_y; i++)
        maze->rooms.y[i] = vector->room_y[i];
}

// Written by: Philip and Mo
void maze_bitmap_load_sample(maze_bitmap_s *maze) {
    maze_bitmap_from_maze_vector(maze, &SAMPLE);
}

// Written by: Philip and Mo
int32_t maze_bitmap_wall_closed(
    const maze_bitmap_s *maze,
    maze_pos pos,
    maze_dir dir
) {
    if (!maze_bitmap_inside(maze, pos))
        return 1;
    return (maze->cells[pos.y][pos.x] & (1u << dir)) != 0;
}

// Written by: Philip and Mo
const maze_cell *maze_bitmap_cell_at(const maze_bitmap_s *maze, maze_pos pos) {
    if (!maze_bitmap_inside(maze, pos))
        return 0;
    return &maze->cells[pos.y][pos.x];
}

// Written by: Philip and Mo
uint8_t maze_bitmap_room_count_x(const maze_bitmap_s *maze) {
    return maze->rooms.n_x;
}

// Written by: Philip and Mo
uint8_t maze_bitmap_room_count_y(const maze_bitmap_s *maze) {
    return maze->rooms.n_y;
}

// Written by: Philip and Mo
uint8_t maze_bitmap_room_boundary_x(const maze_bitmap_s *maze, uint8_t i) {
    return maze->rooms.x[i];
}

// Written by: Philip and Mo
uint8_t maze_bitmap_room_boundary_y(const maze_bitmap_s *maze, uint8_t i) {
    return maze->rooms.y[i];
}
