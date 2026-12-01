#include "maze/gen.h"

#include <stdint.h>

#include "maze/maze.h"
#include "maze/maze_bitmap.h"
#include "maze/maze_types.h"
#include "maze/maze_vector.h"
/* Arbitrary fixed seeds, one board each, taken in turn */
static const uint32_t SEEDS[] = { 0x9e3779b9u, 0x517cc1b7u, 0x2545f491u,
                                  0x1d872b41u, 0x7f4a7c15u, 0xa3c59ac3u,
                                  0x3b9aca07u, 0xc2b2ae35u, 0x85ebca6bu,
                                  0x27d4eb2fu, 0x165667b1u, 0xd3a2646cu };
#define GEN_SEEDS ((int32_t)(sizeof SEEDS / sizeof SEEDS[0]))

// Written by: Mo
static void rng_seed(gen_work *g, uint32_t s) {
    g->rng_state = s ? s : 1u; /* xorshift never escapes zero */
}

// Written by: Mo
static uint32_t rng_next(gen_work *g) {
    uint32_t x = g->rng_state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng_state = x;
    return x;
}

// Written by: Mo
static int32_t rng_below(gen_work *g, int32_t n) {
    return (int32_t)(((rng_next(g) >> 16) * (uint32_t)n) >> 16);
}

// Written by: Mo
/*
 * Cut the board into rooms of 2 to 4 cells
 */
static int32_t split_rooms(gen_work *g, uint8_t *edge, int32_t len) {
    int32_t n = 0, at = 0;

    edge[0] = 0;
    while (at < len) {
        int32_t rem = len - at;
        int32_t size;

        if (rem <= MAZE_ROOM_MAX)
            size = rem;
        else if (rem == MAZE_ROOM_MAX + 1)
            size = MAZE_ROOM_MIN + rng_below(g, 2);
        else
            size = MAZE_ROOM_MIN
                + rng_below(g, MAZE_ROOM_MAX - MAZE_ROOM_MIN + 1);
        at += size;
        edge[++n] = (uint8_t)at;
    }
    return n;
}

// Written by: Mo
static void door_add(gen_work *g, room_pos room, maze_dir dir) {
    int32_t rx = room.x;
    int32_t ry = room.y;

    if (dir == MAZE_DIR_E || dir == MAZE_DIR_W) {
        int32_t col = (dir == MAZE_DIR_E) ? rx : rx - 1;
        int32_t h = g->gen_room_y[ry + 1] - g->gen_room_y[ry];

        g->door_e[ry * g->gen_room_capacity_x + col] =
            (uint8_t)(1 + rng_below(g, h - 1));
    } else {
        int32_t row = (dir == MAZE_DIR_S) ? ry : ry - 1;
        int32_t w = g->gen_room_x[rx + 1] - g->gen_room_x[rx];

        g->door_s[row * g->gen_room_capacity_x + rx] =
            (uint8_t)(1 + rng_below(g, w - 1));
    }
}

// Written by: Mo
/*
 * Join the rooms into a spanning tree with doors two cells wide
 */
static void door_tree(gen_work *g) {
    int32_t rx, ry, sp = 0;

    for (ry = 0; ry < g->gen_rooms_y; ry++)
        for (rx = 0; rx < g->gen_rooms_x; rx++) {
            g->gen_seen[ry * g->gen_room_capacity_x + rx] = 0;
            g->door_e[ry * g->gen_room_capacity_x + rx] = 0;
            g->door_s[ry * g->gen_room_capacity_x + rx] = 0;
        }
    g->gen_seen[0] = 1;
    g->gen_stack[sp++] = room_pos_at(0, 0);
    while (sp > 0) {
        maze_dir cand[4];
        int32_t n = 0, dir;

        rx = g->gen_stack[sp - 1].x;
        ry = g->gen_stack[sp - 1].y;
        for (dir = 0; dir < 4; dir++) {
            int32_t nx = rx + MAZE_DX[dir];
            int32_t ny = ry + MAZE_DY[dir];

            if (nx >= 0 && ny >= 0 && nx < g->gen_rooms_x && ny < g->gen_rooms_y
                && !g->gen_seen[ny * g->gen_room_capacity_x + nx])
                cand[n++] = (maze_dir)dir;
        }
        if (n == 0) {
            sp--; /* nowhere new from here, back up */
            continue;
        }
        dir = cand[rng_below(g, n)];
        door_add(g, room_pos_at(rx, ry), (maze_dir)dir);
        rx += MAZE_DX[dir];
        ry += MAZE_DY[dir];
        g->gen_seen[ry * g->gen_room_capacity_x + rx] = 1;
        g->gen_stack[sp++] = room_pos_at(rx, ry);
    }
}

// Written by: Mo
static int32_t seg_add(
    gen_work *g,
    int32_t n,
    maze_pos pos,
    int32_t len,
    maze_dir dir
) {
    g->segs[n].pos = pos;
    g->segs[n].len = (uint8_t)len;
    g->segs[n].dir = dir;
    return n + 1;
}

// Written by: Mo
static int32_t seg_emit(gen_work *g) {
    uint8_t closed[g->gen_line_length];
    int32_t n = 0, i, j, at;

    for (i = 1; i < g->gen_rooms_x; i++) {
        int32_t wx = g->gen_room_x[i]
            - 1; /* east wall of the room to the left */

        for (j = 0; j < g->gen_rows; j++)
            closed[j] = 1;
        for (j = 0; j < g->gen_rooms_y; j++)
            if (g->door_e[j * g->gen_room_capacity_x + i - 1]) {
                at = g->gen_room_y[j]
                    + g->door_e[j * g->gen_room_capacity_x + i - 1] - 1;
                closed[at] = 0;
                closed[at + 1] = 0;
            }
        j = 0;
        while (j < g->gen_rows) {
            if (!closed[j]) {
                j++;
                continue;
            }
            at = j;
            while (j < g->gen_rows && closed[j])
                j++;
            n = seg_add(g, n, maze_pos_at(wx, at), j - at, MAZE_DIR_E);
        }
    }
    for (i = 1; i < g->gen_rooms_y; i++) {
        int32_t wy = g->gen_room_y[i] - 1; /* south wall of the room above */

        for (j = 0; j < g->gen_cols; j++)
            closed[j] = 1;
        for (j = 0; j < g->gen_rooms_x; j++)
            if (g->door_s[(i - 1) * g->gen_room_capacity_x + j]) {
                at = g->gen_room_x[j]
                    + g->door_s[(i - 1) * g->gen_room_capacity_x + j] - 1;
                closed[at] = 0;
                closed[at + 1] = 0;
            }
        j = 0;
        while (j < g->gen_cols) {
            if (!closed[j]) {
                j++;
                continue;
            }
            at = j;
            while (j < g->gen_cols && closed[j])
                j++;
            n = seg_add(g, n, maze_pos_at(at, wy), j - at, MAZE_DIR_S);
        }
    }
    return n;
}

// Written by: Mo
static int32_t cells_touch(maze_pos a, maze_pos b) {
    int32_t dx = (int32_t)a.x - (int32_t)b.x;
    int32_t dy = (int32_t)a.y - (int32_t)b.y;

    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    return dx <= 1 && dy <= 1;
}

// Written by: Mo
/* shut this cell and its eight neighbours out of further picks */
static void hole_block(
    uint8_t *blocked,
    int32_t cols,
    int32_t rows,
    maze_pos hole
) {
    int32_t dx, dy;

    for (dy = -1; dy <= 1; dy++)
        for (dx = -1; dx <= 1; dx++) {
            int32_t x = (int32_t)hole.x + dx;
            int32_t y = (int32_t)hole.y + dy;

            if (x >= 0 && y >= 0 && x < cols && y < rows)
                blocked[y * cols + x] = 1;
        }
}

// Written by: Mo
/* Place the holes, taking each cell at most once (start x, start y, goal x, goal y) */
static int32_t hole_place(
    gen_work *g,
    maze_pos start,
    maze_pos goal,
    const maze_bitmap_s *maze
) {
    int32_t cols = maze->n_maze_cols;
    int32_t rows = maze->n_maze_rows;
    int32_t num_generated_holes = GEN_HOLES_FOR(rows * cols);
    maze_pos candidate_positions[rows * cols];
    uint8_t blocked_map[rows * cols];
    int32_t ncand = 0, n = 0;

    for (int32_t y = 0; y < rows; y++)
        for (int32_t x = 0; x < cols; x++) {
            maze_pos here = maze_pos_at(x, y);

            blocked_map[y * cols + x] = 0;
            if (!cells_touch(here, start) && !cells_touch(here, goal))
                candidate_positions[ncand++] = here;
        }

    for (int32_t i = 0; i < ncand && n < num_generated_holes; i++) {
        int32_t k = i + rng_below(g, ncand - i);
        maze_pos pick = candidate_positions[k];

        candidate_positions[k] = candidate_positions[i];
        candidate_positions[i] = pick;

        if (blocked_map[pick.y * cols + pick.x])
            continue;

        g->holes[n] = pick;
        n++;
        hole_block(blocked_map, cols, rows, pick);
    }
    return n;
}

/* Pick a cell inside one room */
// Written by: Mo
static int32_t cell_in_room(gen_work *g, const uint8_t *edge, int32_t room) {
    return edge[room] + rng_below(g, edge[room + 1] - edge[room]);
}

// Written by: Mo
/*
 * Assemble the board and hand it to maze_bitmap_from_maze_vector()
 */
void gen_seed_build(maze_bitmap_s *maze, uint32_t seed) {
    maze_vector d;
    gen_work work;
    gen_work *g = &work;

    // Allocate the working arrays here
    int32_t cap_x = maze->n_maze_cols / MAZE_ROOM_MIN + 2;
    int32_t cap_y = maze->n_maze_rows / MAZE_ROOM_MIN + 2;
    int32_t max_segs = cap_x * (cap_y + 1) + cap_y * (cap_x + 1);
    maze_vector_seg seg_storage[max_segs];
    maze_pos hole_storage[GEN_HOLES];
    uint8_t door_e_storage[cap_x * cap_y];
    uint8_t door_s_storage[cap_x * cap_y];
    uint8_t seen_storage[cap_x * cap_y];
    room_pos stack_storage[cap_x * cap_y];
    uint8_t room_x_storage[cap_x + 1];
    uint8_t room_y_storage[cap_y + 1];

    g->segs = seg_storage;
    g->holes = hole_storage;
    g->door_e = door_e_storage;
    g->door_s = door_s_storage;
    g->gen_seen = seen_storage;
    g->gen_stack = stack_storage;
    g->gen_room_x = room_x_storage;
    g->gen_room_y = room_y_storage;
    g->gen_room_capacity_x = cap_x;

    // Split rooms
    rng_seed(g, seed);
    g->gen_rooms_x = split_rooms(g, g->gen_room_x, maze->n_maze_cols);
    g->gen_rooms_y = split_rooms(g, g->gen_room_y, maze->n_maze_rows);

    // Join the rooms with doors
    door_tree(g);

    d.start.x = (uint8_t)cell_in_room(g, g->gen_room_x, 0);
    d.start.y = (uint8_t)cell_in_room(g, g->gen_room_y, 0);
    d.goal.x = (uint8_t)cell_in_room(g, g->gen_room_x, g->gen_rooms_x - 1);
    d.goal.y = (uint8_t)cell_in_room(g, g->gen_room_y, g->gen_rooms_y - 1);

    d.segs = g->segs;
    g->gen_rows = maze->n_maze_rows;
    g->gen_cols = maze->n_maze_cols;
    g->gen_line_length = g->gen_rows > g->gen_cols ? g->gen_rows : g->gen_cols;
    d.nsegs = seg_emit(g);
    d.holes = g->holes;
    d.nholes = hole_place(g, d.start, d.goal, maze);
    d.room_x = g->gen_room_x;
    d.nroom_x = g->gen_rooms_x;
    d.room_y = g->gen_room_y;
    d.nroom_y = g->gen_rooms_y;

    maze_bitmap_from_maze_vector(maze, &d);
}

// Written by: Mo
uint32_t gen_board(maze_bitmap_s *maze, int32_t level) {
    uint32_t seed;

    if (level < 0)
        level = 0;
    seed = SEEDS[level % GEN_SEEDS];
    gen_seed_build(maze, seed);
    return seed;
}
