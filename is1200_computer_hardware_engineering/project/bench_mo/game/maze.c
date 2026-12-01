#include "game/maze.h"
#include "game/maze_sample.h"

void maze_init(maze_bitmap *maze, maze_cell **cells, uint8_t rows, uint8_t cols, uint8_t *room_x, uint8_t room_x_length, uint8_t *room_y, uint8_t room_y_length) {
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

int32_t maze_inside(const maze_bitmap *maze, int32_t x, int32_t y) {
    return x >= 0 && y >= 0 && x < maze->n_maze_cols && y < maze->n_maze_rows;
}

static void wall_close(maze_bitmap *maze, int32_t x, int32_t y, maze_dir dir) {
    int32_t nx;
    int32_t ny;
    if (!maze_inside(maze, x, y)) return;
    nx = x + MAZE_DX[dir];
    ny = y + MAZE_DY[dir];
    maze->cells[y][x] |= (uint8_t)(1u << dir);
    if (maze_inside(maze, nx, ny)) maze->cells[ny][nx] |= (uint8_t)(1u << (dir ^ 2));
}

void maze_build(maze_bitmap *maze, const maze_vector *vector) {
    int32_t x, y, i, k;

    const uint8_t n_maze_rows = maze->n_maze_rows;
    const uint8_t n_maze_cols = maze->n_maze_cols;

    // clean the maze first
    for (y = 0; y < n_maze_rows; y++)
        for (x = 0; x < n_maze_cols; x++)
            maze->cells[y][x] = 0;

    // Seal borders
    for (x = 0; x < n_maze_cols; x++) {
        wall_close(maze, x, 0, MAZE_DIR_N);
        wall_close(maze, x, n_maze_rows - 1, MAZE_DIR_S);
    }
    for (y = 0; y < n_maze_rows; y++) {
        wall_close(maze, 0, y, MAZE_DIR_W);
        wall_close(maze, n_maze_cols - 1, y, MAZE_DIR_E);
    }

    // Rasterise the vector wall runs
    for (i = 0; i < vector->nsegs; i++) {
        const maze_vector_seg *seg = &vector->segs[i];
        for (k = 0; k < seg->len; k++) {
            if (seg->dir == MAZE_DIR_E) {
                wall_close(maze, seg->x, seg->y + k, MAZE_DIR_E);
            } else if (seg->dir == MAZE_DIR_S) {
                wall_close(maze, seg->x + k, seg->y, MAZE_DIR_S);
            }
        }
    }

    // mark holes
    for (i = 0; i < vector->nholes; i++) {
        uint16_t p = vector->holes[i];
        if (p < (uint16_t)(n_maze_rows * n_maze_cols))
            maze->cells[p / n_maze_cols][p % n_maze_cols] |= MAZE_HOLE;
    }

    // mark endpoints
    maze->start = vector->start;
    maze->goal = vector->goal;
    maze->cells[maze->start.y][maze->start.x] |= MAZE_START;
    maze->cells[maze->goal.y][maze->goal.x] |= MAZE_GOAL;

    // Copy the room lattice into the runtime maze.
    maze->rooms.n_x = (vector->nroom_x >= maze->rooms.x_length) ? maze->rooms.x_length - 1 : (uint8_t)vector->nroom_x;
    maze->rooms.n_y = (vector->nroom_y >= maze->rooms.y_length) ? maze->rooms.y_length - 1 : (uint8_t)vector->nroom_y;

    for (i = 0; i <= maze->rooms.n_x; i++)
        maze->rooms.x[i] = vector->room_x[i];
    for (i = 0; i <= maze->rooms.n_y; i++)
        maze->rooms.y[i] = vector->room_y[i];
}

void maze_load_sample(maze_bitmap *maze) {
    maze_build(maze, &SAMPLE);
}

int32_t maze_wall_closed(const maze_bitmap *maze, int32_t x, int32_t y, maze_dir dir) {
    if (!maze_inside(maze, x, y)) return 1;
    return (maze->cells[y][x] & (1u << dir)) != 0;
}

const maze_cell *maze_cell_at(const maze_bitmap *maze, int32_t x, int32_t y) {
    if (!maze_inside(maze, x, y)) return 0;
    return &maze->cells[y][x];
}

uint8_t maze_room_count_x(const maze_bitmap *maze) {
    return maze->rooms.n_x;
}

uint8_t maze_room_count_y(const maze_bitmap *maze) {
    return maze->rooms.n_y;
}

uint8_t maze_room_boundary_x(const maze_bitmap *maze, uint8_t i) {
    return maze->rooms.x[i];
}

uint8_t maze_room_boundary_y(const maze_bitmap *maze, uint8_t i) {
    return maze->rooms.y[i];
}
