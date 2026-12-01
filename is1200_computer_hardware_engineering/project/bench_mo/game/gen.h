#ifndef GEN_H
#define GEN_H
#include <stdint.h>

#include "game/maze.h"

/* The generator. It works in vector form, which is how the policy reads: cut the
 * board into rooms of 2 to 4 cells, join the rooms into a spanning tree with
 * doors two cells wide, scatter holes, then hand the result to maze_build() and
 * check it. Nothing here touches the cell grid directly. */

#define GEN_HOLES 40 /* holes per board */
#define GEN_SEED_TRIES 6 /* seeds tried before giving up on a level */

typedef struct gen_work {
    uint32_t rng_state;

    maze_vector_seg *segs;
    uint16_t *hole_at;
    uint8_t *hole_x;
    uint8_t *hole_y;

    /* door position along a room boundary, stored as 1 + offset so 0 means none */
    uint8_t *door_e;
    uint8_t *door_s;
    uint8_t *gen_seen;
    uint16_t *gen_stack;
    uint8_t *gen_room_x;
    uint8_t *gen_room_y;
    int32_t gen_room_capacity_x;
    int32_t gen_line_length;
    int32_t gen_rows;
    int32_t gen_cols;
    int32_t gen_rooms_x;
    int32_t gen_rooms_y;
} gen_work;

/* Build the board for this level. The seed comes from a fixed list indexed by
 * level, so the boards look random but repeat exactly from run to run, which is
 * what makes a bad board reproducible; the next seed is tried if a board fails
 * its checks. Returns the seed used, or 0 if none of them worked, in which case
 * the sample board is loaded instead. Holds no state between calls. */
uint32_t gen_board(maze_bitmap *maze, int32_t level);

/* Build the board for one specific seed, whatever it is, and return the
 * check_run() result: 0 if the board is good, otherwise the bits that failed.
 * gen_board() is this in a loop over the seed list. Exposed so a test can sweep
 * many seeds and measure how often a board has to be thrown away. */
uint32_t gen_seed_build(maze_bitmap *maze, uint32_t seed);

/* the spanning tree of doors over a room lattice that is already set up in g */
void door_tree(gen_work *g);

#endif
