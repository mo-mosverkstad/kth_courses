#ifndef GAME_SESSION_H
#define GAME_SESSION_H

#include <stdint.h>

#include "driver/vga.h"
#include "game_core/render_util.h"
#include "maze/control_ball.h"
#include "maze/maze.h"
#include "maze/maze_bitmap.h"
#include "maze/maze_solver.h"
#include "maze/maze_types.h"

/* Maximum columns and row defintions */
#define GAME_MAX_COLS ((VGA_DEFAULT_W - RENDER_WALL_SIZE) / RENDER_CELL_PITCH)
#define GAME_MAX_ROWS ((VGA_DEFAULT_H - RENDER_WALL_SIZE) / RENDER_CELL_PITCH)

/* 
 * Maximum room number definitions
 * rooms are at least MAZE_ROOM_MIN cells each plus both end boundaries
 */
#define GAME_ROOM_CAP_X (GAME_MAX_COLS / MAZE_ROOM_MIN + 2)
#define GAME_ROOM_CAP_Y (GAME_MAX_ROWS / MAZE_ROOM_MIN + 2)

/*
 * Physical storage for necessary data structures
 */
typedef struct game_storage {
    maze_cell
        cells[GAME_MAX_ROWS * GAME_MAX_COLS]; // for bitmap-representation maze
    maze_cell *row_ptr[GAME_MAX_ROWS];
    uint8_t room_x[GAME_ROOM_CAP_X];
    uint8_t room_y[GAME_ROOM_CAP_Y];
    maze_dir flow[GAME_MAX_ROWS * GAME_MAX_COLS]; // for maze-solver
} game_storage_s;

typedef struct game_session {
    maze_bitmap_s maze;
    maze_solver_s solver;
    control_ball_s ball;

    int32_t cols;
    int32_t rows;
    render_origin origin; // where render_center() put this board on screen

    game_storage_s storage; // plumbing: only game_session_init() touches it
} game_session_s;

/* point the maze and solver at buffers of this shape, and centre it on screen */
void game_session_init(game_session_s *session, int32_t cols, int32_t rows);

/*
 * Generate the level. Does not present it: a new board has to reach every pixel
 * buffer, not just the current one, so the caller decides how.
 */
void game_session_load_level(game_session_s *session, int32_t level);

/* draw the whole board and ball into the buffer the caller has already begun */
void game_session_render(const game_session_s *session);

// Events produced during an animation tick
typedef enum {
    GAME_EVENT_NONE = 0,
    GAME_EVENT_HOLE = 1 << 0,
    GAME_EVENT_COMPLETED = 1 << 1,
} game_event_e;

// One animation frame. returns bitmask of game_event_e
game_event_e game_session_tick(
    game_session_s *session,
    int32_t tilt_x,
    int32_t tilt_y
);

// One animation frame with direct velocity. returns bitmask of game_event_e
game_event_e game_session_tick_velocity(
    game_session_s *session,
    int32_t vel_x,
    int32_t vel_y
);

/*
 * The tilt the solver would apply. Autosolver produces tilt_x and tilt_y by writing them
 * to their given addresses
 */
void game_session_autosolve(
    const game_session_s *session,
    int32_t *tilt_x,
    int32_t *tilt_y
);

int32_t game_session_completed(const game_session_s *session);
int32_t game_session_hole_collision(const game_session_s *session);

#endif
