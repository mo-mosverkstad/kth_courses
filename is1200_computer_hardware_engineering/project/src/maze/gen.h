/*
 * Maze generator. Every seed yields a valid board, so nothing checks the result
 * afterwards. What makes that safe:
 *
 *   - rooms are split into runs of MAZE_ROOM_MIN..MAZE_ROOM_MAX cells and are
 *     open inside, so no corridor is one cell wide and no open area reaches five
 *   - door_tree() joins the rooms with exactly one door per room it discovers,
 *     so the rooms form a tree and there is one route between any two of them
 *   * hole_place() returns holes that pairwise do not touch, and a set of cells
 *     that never touch cannot cut a corridor two or more cells wide, so holes
 *     can narrow the route but never close it
 *   - maze_bitmap_from_maze_vector() seals the border first and only ever closes
 *     walls after that, so the ball cannot leave the board
 */

#ifndef GEN_H
#define GEN_H
#include <stdint.h>

#include "maze/maze_bitmap.h"
#include "maze/maze_types.h"
#include "maze/maze_vector.h"

#define GEN_HOLES 40 /* storage for the largest board */
#define GEN_HOLES_FOR(cells) \
    ((cells) / 28 < GEN_HOLES \
         ? (cells) / 28 \
         : GEN_HOLES) /* How many holes to be generated */

typedef struct gen_work {
    uint32_t rng_state;

    maze_vector_seg *segs;
    maze_pos *holes;

    /* door position along a room boundary, stored as 1 + offset so 0 means none */
    uint8_t *door_e;
    uint8_t *door_s;
    uint8_t *gen_seen;
    room_pos *gen_stack;
    uint8_t *gen_room_x;
    uint8_t *gen_room_y;
    int32_t gen_room_capacity_x;
    int32_t gen_line_length;
    int32_t gen_rows;
    int32_t gen_cols;
    int32_t gen_rooms_x;
    int32_t gen_rooms_y;
} gen_work;

/* 
 * Build the board for this level. The seed comes from a fixed list indexed by level
 */
uint32_t gen_board(maze_bitmap_s *maze, int32_t level);

/* Build the board for one specific seed */
void gen_seed_build(maze_bitmap_s *maze, uint32_t seed);

#endif
