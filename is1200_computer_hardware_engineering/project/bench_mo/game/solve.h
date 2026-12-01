#ifndef SOLVE_H
#define SOLVE_H
#include <stdint.h>

#include "game/maze.h"

/* The auto solver: a breadth-first search from the goal that leaves, in every
 * cell, the direction of the next step towards the goal. Following it therefore
 * walks a shortest route. Holes are never routed over. */

/* Bind caller-owned direction-map storage for a maze of this size. */
void solve_init(maze_dir *storage, uint8_t rows, uint8_t cols);

/* Run the search on the board currently built. Returns 1 if the start can reach
 * the goal. Call once per board, before solve_dir(). */
int32_t solve_run(const maze_bitmap *maze);

/* The way out of this cell, or MAZE_NO_DIR at the goal and in any cell with no
 * hole-free route to it. */
int32_t solve_dir(int32_t cx, int32_t cy);

#endif
