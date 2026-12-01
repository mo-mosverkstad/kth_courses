/*
 * Auto solver using breadth-first search from goal to start (Backwards)
 * where a shortest distance route is calculated
 */

#ifndef MAZE_SOLVER_H
#define MAZE_SOLVER_H
#include <stdint.h>

#include "maze/maze.h"
#include "maze/maze_bitmap.h"
#include "maze/maze_types.h"

/*
 * Maze solver struct
 * the array flow contains a lookup table for each grid cell direction towards goal
 */
typedef struct maze_solver {
    maze_dir *flow;
    uint8_t rows;
    uint8_t cols;
} maze_solver_s;

/*
 * Initialize maze solver struct
 */
void create_maze_solver(
    maze_solver_s *solver,
    maze_dir *storage,
    uint8_t rows,
    uint8_t cols
);

/*
 * Run the maze solver on the maze bitmap
 * Returns 1 if the start can reach the goal
 * Call once per board, before maze_solver_dir()
 */
int32_t maze_solver_run(maze_solver_s *solver, const maze_bitmap_s *maze);

/*
 * Retrieve the direction of the solved lookup where to go next from grid coordinate (cx, cy)
 */
maze_dir maze_solver_dir(const maze_solver_s *solver, maze_pos pos);

#endif
