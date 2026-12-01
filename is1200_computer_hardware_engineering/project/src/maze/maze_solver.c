#include "maze/maze_solver.h"

#include <stdint.h>

#include "maze/maze_bitmap.h"
#include "maze/maze_types.h"

// Written by: Philip and Mo
void create_maze_solver(
    maze_solver_s *solver,
    maze_dir *storage,
    uint8_t rows,
    uint8_t cols
) {
    solver->flow = storage;
    solver->rows = rows;
    solver->cols = cols;
}

// Written by: Philip and Mo
maze_dir maze_solver_dir(const maze_solver_s *solver, maze_pos pos) {
    if (pos.x >= solver->cols || pos.y >= solver->rows)
        return MAZE_NO_DIR;
    return solver->flow[pos.y * solver->cols + pos.x];
}

// Written by: Philip and Mo
int32_t maze_solver_run(maze_solver_s *solver, const maze_bitmap_s *maze) {
    maze_dir *flow = solver->flow;
    uint8_t flow_cols = solver->cols;
    int32_t x, y, dir, head = 0, tail = 0, gx = -1, gy = -1;
    uint16_t cells = (uint16_t)maze->n_maze_rows * maze->n_maze_cols;
    uint8_t seen[cells];
    maze_pos work[cells];
    if (!flow || solver->rows != maze->n_maze_rows
        || flow_cols != maze->n_maze_cols)
        return 0;
    for (y = 0; y < maze->n_maze_rows; y++)
        for (x = 0; x < maze->n_maze_cols; x++) {
            flow[y * flow_cols + x] = MAZE_NO_DIR;
            seen[y * flow_cols + x] = 0;
            if (*maze_bitmap_cell_at(maze, maze_pos_at(x, y)) & MAZE_GOAL) {
                gx = x;
                gy = y;
            }
        }
    if (gx < 0)
        return 0;
    seen[gy * flow_cols + gx] = 1;
    work[tail] = maze_pos_at(gx, gy);
    tail++;
    while (head < tail) {
        maze_pos at = work[head++];
        x = at.x;
        y = at.y;
        for (dir = 0; dir < 4; dir++) {
            maze_pos next = maze_pos_at(x + MAZE_DX[dir], y + MAZE_DY[dir]);
            int32_t nx = next.x, ny = next.y;
            if (!maze_bitmap_inside(maze, next) || seen[ny * flow_cols + nx])
                continue;
            if (*maze_bitmap_cell_at(maze, maze_pos_at(x, y)) & (1u << dir))
                continue;
            if (*maze_bitmap_cell_at(maze, next) & MAZE_HOLE)
                continue;
            seen[ny * flow_cols + nx] = 1;
            flow[ny * flow_cols + nx] = (maze_dir)(dir ^ 2);
            work[tail] = next;
            tail++;
        }
    }
    return seen[maze->start.y * flow_cols + maze->start.x] != 0;
}
