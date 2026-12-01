#include "game/solve.h"

static uint8_t *flow;
static uint8_t flow_rows, flow_cols;

void solve_init(maze_dir *storage, uint8_t rows, uint8_t cols) {
    flow = storage;
    flow_rows = rows;
    flow_cols = cols;
}

int32_t solve_dir(int32_t x, int32_t y) {
    if (x < 0 || y < 0 || x >= flow_cols || y >= flow_rows) return MAZE_NO_DIR;
    return flow[y * flow_cols + x];
}

int32_t solve_run(const maze_bitmap *maze) {
    int32_t x, y, dir, head = 0, tail = 0, gx = -1, gy = -1;
    uint16_t cells = (uint16_t)maze->n_maze_rows * maze->n_maze_cols;
    uint8_t seen[cells];
    uint16_t work[cells];
    if (!flow || flow_rows != maze->n_maze_rows || flow_cols != maze->n_maze_cols)
        return 0;
    for (y = 0; y < maze->n_maze_rows; y++) for (x = 0; x < maze->n_maze_cols; x++) {
        flow[y * flow_cols + x] = MAZE_NO_DIR;
        seen[y * flow_cols + x] = 0;
        if (*maze_cell_at(maze, x, y) & MAZE_GOAL) {
            gx = x;
            gy = y;
        }
    }
    if (gx < 0) return 0;
    seen[gy * flow_cols + gx] = 1; work[tail++] = gy * flow_cols + gx;
    while (head < tail) {
        uint16_t i = work[head++];
        x = i % flow_cols;
        y = i / flow_cols;
        for (dir = 0; dir < 4; dir++) {
            int32_t nx = x + MAZE_DX[dir], ny = y + MAZE_DY[dir];
            if (!maze_inside(maze, nx, ny) || seen[ny * flow_cols + nx]) continue;
            if (*maze_cell_at(maze, x, y) & (1u << dir)) continue;
            if (*maze_cell_at(maze, nx, ny) & MAZE_HOLE) continue;
            seen[ny * flow_cols + nx] = 1;
            flow[ny * flow_cols + nx] = (maze_dir)(dir ^ 2);
            work[tail++] = ny * flow_cols + nx;
        }
    }
    return seen[maze->start.y * flow_cols + maze->start.x] != 0;
}
