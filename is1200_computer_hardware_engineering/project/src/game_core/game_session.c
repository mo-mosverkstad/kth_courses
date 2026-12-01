#include "game_core/game_session.h"

#include "../lib/dtekv-lib.h"
#include "common.h"
#include "driver/vga.h"
#include "game_core/render.h"
#include "game_core/render_util.h"
#include "maze/control_ball.h"
#include "maze/gen.h"
#include "maze/maze_bitmap.h"
#include "maze/maze_solver.h"
#include "maze/maze_types.h"

// Written by: Philip and Mo
void game_session_init(game_session_s *session, int32_t cols, int32_t rows) {
    for (int32_t i = 0; i < rows; i++) {
        session->storage.row_ptr[i] = &session->storage.cells[i * cols];
    }
    create_maze_bitmap(
        &session->maze,
        session->storage.row_ptr,
        (uint8_t)rows,
        (uint8_t)cols,
        session->storage.room_x,
        (uint8_t)GAME_ROOM_CAP_X,
        session->storage.room_y,
        (uint8_t)GAME_ROOM_CAP_Y
    );
    create_maze_solver(
        &session->solver,
        session->storage.flow,
        (uint8_t)rows,
        (uint8_t)cols
    );
    session->origin = render_center(cols, rows);
    session->cols = cols;
    session->rows = rows;
}

// Written by: Mo
void game_session_load_level(game_session_s *session, int32_t level) {
    uint32_t seed = gen_board(&session->maze, (int32_t)level);

    print("level ");
    print_dec((uint32_t)level);
    print(" size ");
    print_dec((uint32_t)session->cols);
    print("x");
    print_dec((uint32_t)session->rows);
    print(" seed ");
    print_hex32(seed);
    print("\n");

    maze_solver_run(&session->solver, &session->maze);
    control_ball_init(&session->ball, &session->maze);
}

// Written by: Philip and Mo
void game_session_render(const game_session_s *session) {
    render_board(&session->maze, session->origin);
    render_ball(session->origin, control_ball_pixel(&session->ball));
}

// Written by: Philip and Mo
static game_event_e game_session_frame_finish(game_session_s *session) {
    game_event_e events = GAME_EVENT_NONE;
    if (control_ball_hole_collision(&session->ball, &session->maze)) {
        events |= GAME_EVENT_HOLE;
        // Reset to start
        control_ball_init(&session->ball, &session->maze);
    }
    if (control_ball_completed(&session->ball)) {
        events |= GAME_EVENT_COMPLETED;
    }

    vga_begin_frame();

    irect_s dirty_rect;
    if (vga_stale_rect(&dirty_rect)) {
        render_board_rect(&session->maze, session->origin, dirty_rect);
    }

    render_ball(session->origin, control_ball_pixel(&session->ball));

    vga_show();
    return events;
}

// Written by: Philip and Mo
game_event_e game_session_tick(
    game_session_s *session,
    int32_t tilt_x,
    int32_t tilt_y
) {
    control_ball_step(&session->ball, &session->maze, tilt_x, tilt_y);
    return game_session_frame_finish(session);
}

// Written by: Philip and Mo
game_event_e game_session_tick_velocity(
    game_session_s *session,
    int32_t vel_x,
    int32_t vel_y
) {
    control_ball_step_velocity(&session->ball, &session->maze, vel_x, vel_y);
    return game_session_frame_finish(session);
}

#define AUTOSOLVE_SPEED_TURN fp_from_int(1)     // 1 px/frame through turns
#define AUTOSOLVE_SPEED_STRAIGHT fp_from_int(2) // 2 px/frame in straights

#define AS_LIMIT_TURN(a) \
    clamp_i32(a, -AUTOSOLVE_SPEED_TURN, AUTOSOLVE_SPEED_TURN)

// Written by: Philip and Mo
void game_session_autosolve(
    const game_session_s *session,
    int32_t *tilt_x,
    int32_t *tilt_y
) {
    maze_pos cell = control_ball_cell(&session->ball);
    cell.x = (uint8_t)clamp_i32(cell.x, 0, session->cols - 1);
    cell.y = (uint8_t)clamp_i32(cell.y, 0, session->rows - 1);

    maze_dir dir = maze_solver_dir(&session->solver, cell);
    fix24_8 dx = cell_to_center_fp(cell.x) - control_ball_pos_x(&session->ball);
    fix24_8 dy = cell_to_center_fp(cell.y) - control_ball_pos_y(&session->ball);

    // if we are at the goal or lost, just go to the center
    if (dir == MAZE_NO_DIR) {
        *tilt_x = AS_LIMIT_TURN(dx);
        *tilt_y = AS_LIMIT_TURN(dy);
        return;
    }

    // speed up if the next cell continues the same direction
    maze_dir next_dir = maze_solver_dir(
        &session->solver,
        maze_pos_at(cell.x + MAZE_DX[dir], cell.y + MAZE_DY[dir])
    );
    fix24_8 max_speed = (next_dir == dir) ? AUTOSOLVE_SPEED_STRAIGHT
                                          : AUTOSOLVE_SPEED_TURN;

    if (MAZE_DX[dir] != 0) {
        *tilt_x = (MAZE_DX[dir] > 0) ? max_speed : -max_speed;
        *tilt_y = AS_LIMIT_TURN(dy);
    } else {
        *tilt_x = AS_LIMIT_TURN(dx);
        *tilt_y = (MAZE_DY[dir] > 0) ? max_speed : -max_speed;
    }
}

// Written by: Philip and Mo
int32_t game_session_completed(const game_session_s *session) {
    return control_ball_completed(&session->ball);
}

// Written by: Philip and Mo
int32_t game_session_hole_collision(const game_session_s *session) {
    return control_ball_hole_collision(&session->ball, &session->maze);
}
