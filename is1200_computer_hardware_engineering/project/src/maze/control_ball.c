#include "maze/control_ball.h"

#include <stdbool.h>
#include <stdint.h>

#include "common.h"
#include "game_core/render_util.h"
#include "maze/maze_bitmap.h"
#include "maze/maze_types.h"

// outer edge of cell's north/west wall
// Written by: Philip and Mo
static inline fix24_8 cell_wall_start_fp(int32_t cell) {
    return fp_from_int(cell * RENDER_CELL_PITCH);
}
// inner edge of cell's north/west wall (corridor entrance)
// Written by: Philip and Mo
static inline fix24_8 cell_wall_end_fp(int32_t cell) {
    return fp_from_int(cell * RENDER_CELL_PITCH + RENDER_WALL_SIZE);
}

#define BALL_RADIUS_FP fp_from_int(RENDER_BALL_RADIUS)
#define HOLE_COLLISION_RADIUS_FP fp_from_int(2)

// Movement tuning
#define ACCEL_NUM 1
#define ACCEL_DEN 2
#define FRICTION_NUM 250
#define FRICTION_DEN 256
#define MAX_VELOCITY ((FP_SCALE * 5) / 2) // 2.5 pixels per frame max
#define MIN_VELOCITY (FP_SCALE / 32)
#define COLLISION_ITERATIONS 2

// Written by: Philip and Mo
void control_ball_init(control_ball_s *ball, const maze_bitmap_s *maze) {
    ball->pos_x = cell_to_center_fp(maze->start.x);
    ball->pos_y = cell_to_center_fp(maze->start.y);
    ball->vel_x = 0;
    ball->vel_y = 0;
    ball->dwell = 0;
}

// Written by: Philip and Mo
fix24_8 control_ball_pos_x(const control_ball_s *ball) {
    return ball->pos_x;
}
// Written by: Philip and Mo
fix24_8 control_ball_pos_y(const control_ball_s *ball) {
    return ball->pos_y;
}

// Written by: Philip and Mo
ivec2_s control_ball_pixel(const control_ball_s *ball) {
    return ivec2(fp_to_int(ball->pos_x), fp_to_int(ball->pos_y));
}

// Written by: Philip and Mo
maze_pos control_ball_cell(const control_ball_s *ball) {
    ivec2_s px = control_ball_pixel(ball);
    int32_t cx = (px.x - 1) / RENDER_CELL_PITCH;
    int32_t cy = (px.y - 1) / RENDER_CELL_PITCH;
    return maze_pos_at((cx < 0) ? 0 : cx, (cy < 0) ? 0 : cy);
}

// resolves collision between the circular ball and a AABB
// Written by: Philip and Mo
static void collide_circle_aabb(
    control_ball_s *ball,
    int32_t min_x,
    int32_t max_x,
    int32_t min_y,
    int32_t max_y
) {
    // closest point on the AABB to the ball center
    int32_t cx = clamp_i32(ball->pos_x, min_x, max_x);
    int32_t cy = clamp_i32(ball->pos_y, min_y, max_y);
    int32_t dx = ball->pos_x - cx;
    int32_t dy = ball->pos_y - cy;

    int32_t dist_sq = dx * dx + dy * dy;
    int32_t rad_sq = BALL_RADIUS_FP * BALL_RADIUS_FP;
    if (dist_sq >= rad_sq)
        return;

    // touched wall but not fully inside
    if (dist_sq > 0) {
        fix24_8 dist = sqrt_u32(dist_sq);
        ball->pos_x = cx + (dx * BALL_RADIUS_FP) / dist;
        ball->pos_y = cy + (dy * BALL_RADIUS_FP) / dist;

        int32_t dot = ball->vel_x * dx + ball->vel_y * dy;
        if (dot < 0) {
            ball->vel_x -= (dot * dx) / dist_sq;
            ball->vel_y -= (dot * dy) / dist_sq;
        }
        return;
    }

    // ball center is inside wall
    // fallback to push out along shallowest axis
    int32_t dist_le = ball->pos_x - min_x;
    int32_t dist_ri = max_x - ball->pos_x;
    int32_t dist_up = ball->pos_y - min_y;
    int32_t dist_do = max_y - ball->pos_y;

    int32_t min_x_dist = (dist_le < dist_ri) ? dist_le : dist_ri;
    int32_t min_y_dist = (dist_up < dist_do) ? dist_up : dist_do;
    if (min_x_dist < min_y_dist) {
        if (dist_le < dist_ri) {
            ball->pos_x = min_x - BALL_RADIUS_FP;
            if (ball->vel_x > 0)
                ball->vel_x = 0;
        } else {
            ball->pos_x = max_x + BALL_RADIUS_FP;
            if (ball->vel_x < 0)
                ball->vel_x = 0;
        }
    } else {
        if (dist_up < dist_do) {
            ball->pos_y = min_y - BALL_RADIUS_FP;
            if (ball->vel_y > 0)
                ball->vel_y = 0;
        } else {
            ball->pos_y = max_y + BALL_RADIUS_FP;
            if (ball->vel_y < 0)
                ball->vel_y = 0;
        }
    }
}

// Written by: Philip and Mo
static void control_ball_collide_walls(
    control_ball_s *ball,
    const maze_bitmap_s *maze
) {
    ivec2_s px = control_ball_pixel(ball);

    // Cells overlapping with the ball (+1px margin). max 2x2
#define CLAMP_CELL(px, offset, max_cells) \
    clamp_i32(((px) + (offset)) / RENDER_CELL_PITCH, 0, (max_cells) - 1)

    int32_t c_min =
        CLAMP_CELL(px.x, -(RENDER_BALL_RADIUS + 1), maze->n_maze_cols);
    int32_t c_max =
        CLAMP_CELL(px.x, +(RENDER_BALL_RADIUS + 1), maze->n_maze_cols);
    int32_t r_min =
        CLAMP_CELL(px.y, -(RENDER_BALL_RADIUS + 1), maze->n_maze_rows);
    int32_t r_max =
        CLAMP_CELL(px.y, +(RENDER_BALL_RADIUS + 1), maze->n_maze_rows);
#undef CLAMP_CELL

    // Resolve collisions against the wall segments (north, west, both overlapping)
    for (int32_t i = 0; i < COLLISION_ITERATIONS; i++) {
        // horizontal wall segments
        // the +1 extra is there to get the south wall of last cell
        for (int32_t r = r_min; r <= r_max + 1; r++) {
            for (int32_t c = c_min; c <= c_max; c++) {
                if (maze_bitmap_wall_closed(
                        maze,
                        maze_pos_at(c, r),
                        MAZE_DIR_N
                    ))
                {
                    collide_circle_aabb(
                        ball,
                        cell_wall_end_fp(c),       // right after corner
                        cell_wall_start_fp(c + 1), // start of next over
                        cell_wall_start_fp(r),
                        cell_wall_end_fp(r)
                    );
                }
            }
        }
        // vertical wall segments
        for (int32_t r = r_min; r <= r_max; r++) {
            for (int32_t c = c_min; c <= c_max + 1; c++) {
                if (maze_bitmap_wall_closed(
                        maze,
                        maze_pos_at(c, r),
                        MAZE_DIR_W
                    ))
                {
                    collide_circle_aabb(
                        ball,
                        cell_wall_start_fp(c),
                        cell_wall_end_fp(c),
                        cell_wall_end_fp(r),      // right after corner
                        cell_wall_start_fp(r + 1) // start of next over
                    );
                }
            }
        }
        // corners
        for (int32_t r = r_min; r <= r_max + 1; r++) {
            for (int32_t c = c_min; c <= c_max + 1; c++) {
                if (maze_bitmap_wall_closed(maze, maze_pos_at(c, r), MAZE_DIR_W)
                    || maze_bitmap_wall_closed(
                        maze,
                        maze_pos_at(c, r - 1),
                        MAZE_DIR_W
                    )
                    || maze_bitmap_wall_closed(
                        maze,
                        maze_pos_at(c, r),
                        MAZE_DIR_N
                    )
                    || maze_bitmap_wall_closed(
                        maze,
                        maze_pos_at(c - 1, r),
                        MAZE_DIR_N
                    ))
                {
                    collide_circle_aabb(
                        ball,
                        cell_wall_start_fp(c),
                        cell_wall_end_fp(c),
                        cell_wall_start_fp(r),
                        cell_wall_end_fp(r)
                    );
                }
            }
        }
    }
}

// Written by: Philip and Mo
static void control_ball_clamp_board(
    control_ball_s *ball,
    const maze_bitmap_s *maze
) {
    // same calculation for min x/y
    fix24_8 min_board = cell_wall_end_fp(0) + BALL_RADIUS_FP;
    fix24_8 max_board_x = cell_wall_start_fp(maze->n_maze_cols)
        - BALL_RADIUS_FP;
    fix24_8 max_board_y = cell_wall_start_fp(maze->n_maze_rows)
        - BALL_RADIUS_FP;
    ball->pos_x = clamp_i32(ball->pos_x, min_board, max_board_x);
    ball->pos_y = clamp_i32(ball->pos_y, min_board, max_board_y);
}

// Written by: Philip and Mo
static void control_ball_update_dwell(
    control_ball_s *ball,
    const maze_bitmap_s *maze
) {
    maze_pos cell = control_ball_cell(ball);

    if (!maze_bitmap_inside(maze, cell)
        || !(*maze_bitmap_cell_at(maze, cell) & MAZE_GOAL))
    {
        ball->dwell = 0;
        return;
    }

    fix24_8 dx = ball->pos_x - cell_to_center_fp(cell.x);
    fix24_8 dy = ball->pos_y - cell_to_center_fp(cell.y);
    if (dx * dx + dy * dy
        >= HOLE_COLLISION_RADIUS_FP * HOLE_COLLISION_RADIUS_FP)
    {
        ball->dwell = 0;
        return;
    }

    if (ball->dwell < CONTROL_BALL_DWELL)
        ball->dwell++;
}

// Written by: Philip and Mo
static void control_ball_resolve_collisions(
    control_ball_s *ball,
    const maze_bitmap_s *maze
) {
    ball->pos_x += ball->vel_x;
    ball->pos_y += ball->vel_y;

    control_ball_collide_walls(ball, maze);
    control_ball_clamp_board(ball, maze);
    control_ball_update_dwell(ball, maze);
}

// Written by: Philip and Mo
void control_ball_step_velocity(
    control_ball_s *ball,
    const maze_bitmap_s *maze,
    fix24_8 vel_x,
    fix24_8 vel_y
) {
    ball->vel_x = vel_x;
    ball->vel_y = vel_y;
    control_ball_resolve_collisions(ball, maze);
}

// Written by: Philip and Mo
void control_ball_step(
    control_ball_s *ball,
    const maze_bitmap_s *maze,
    int32_t tilt_x,
    int32_t tilt_y
) {
    // acceleration from tilt
    ball->vel_x += (tilt_x * ACCEL_NUM) / ACCEL_DEN;
    ball->vel_y += (tilt_y * ACCEL_NUM) / ACCEL_DEN;
    // friction
    ball->vel_x = (ball->vel_x * FRICTION_NUM) / FRICTION_DEN;
    ball->vel_y = (ball->vel_y * FRICTION_NUM) / FRICTION_DEN;
    // clamp maximum velocity
    ball->vel_x = clamp_i32(ball->vel_x, -MAX_VELOCITY, MAX_VELOCITY);
    ball->vel_y = clamp_i32(ball->vel_y, -MAX_VELOCITY, MAX_VELOCITY);

    // stop slight subpixel sliding
    if (tilt_x == 0 && ball->vel_x > -MIN_VELOCITY
        && ball->vel_x < MIN_VELOCITY)
        ball->vel_x = 0;
    if (tilt_y == 0 && ball->vel_y > -MIN_VELOCITY
        && ball->vel_y < MIN_VELOCITY)
        ball->vel_y = 0;

    control_ball_resolve_collisions(ball, maze);
}

// Written by: Philip and Mo
int32_t control_ball_hole_collision(
    const control_ball_s *ball,
    const maze_bitmap_s *maze
) {
    maze_pos cell = control_ball_cell(ball);
    if (!maze_bitmap_inside(maze, cell))
        return 0;
    if (!(*maze_bitmap_cell_at(maze, cell) & MAZE_HOLE))
        return 0;

    fix24_8 b2h_dx = ball->pos_x - cell_to_center_fp(cell.x);
    fix24_8 b2h_dy = ball->pos_y - cell_to_center_fp(cell.y);
    return (b2h_dx * b2h_dx + b2h_dy * b2h_dy)
        <= (HOLE_COLLISION_RADIUS_FP * HOLE_COLLISION_RADIUS_FP);
}

// Written by: Philip and Mo
int32_t control_ball_completed(const control_ball_s *ball) {
    return ball->dwell >= CONTROL_BALL_DWELL;
}
