#include "game_core/render.h"

#include <stdint.h>

#include "common.h"
#include "driver/vga.h"
#include "maze/maze_bitmap.h"
#include "maze/maze_types.h"

// Written by: Philip and Mo
render_origin render_center(int32_t cols, int32_t rows) {
    render_origin org;

    org.x = (vga_width() - render_board_width(cols)) / 2;
    org.y = (vga_height() - render_board_height(rows)) / 2;
    if (org.x < 0)
        org.x = 0;
    if (org.y < 0)
        org.y = 0;
    return org;
}

/* set by render_init(); .bss is not cleared at boot */
/*
 * Derived once by render_init() from the pixel format the hardware reports, then
 * only ever read. Grouped so it is visible at a glance that this is one cached
 * palette and not eight pieces of drifting state.
 */
typedef struct render_palette {
    uint32_t surround;
    uint32_t wall;
    uint32_t floor;
    uint32_t hole;
    uint32_t start;
    uint32_t goal;
    uint32_t ball;
    uint32_t ball_mark;
} render_palette;

static render_palette pal;

// Written by: Mo
void render_init(void) {
    pal.surround = vga_rgb(32, 16, 0);
    pal.wall = vga_rgb(96, 64, 32);
    pal.floor = vga_rgb(224, 192, 128);
    pal.hole = vga_rgb(0, 0, 0);
    pal.start = vga_rgb(0, 160, 0);
    pal.goal = vga_rgb(0, 0, 224); /* not the ball rim colour */
    pal.ball = vga_rgb(255, 255, 255);
    pal.ball_mark = vga_rgb(224, 0, 0);
}

// One lattice block per cell corner
// cx == columns and cy == rows draw the closing east and south border.
// Written by: Philip and Mo
static void render_block(
    const maze_bitmap_s *maze,
    render_origin org,
    maze_pos cell
) {
    int32_t cx = cell.x;
    int32_t cy = cell.y;
    int32_t x0 = org.x + cx * RENDER_CELL_PITCH;
    int32_t y0 = org.y + cy * RENDER_CELL_PITCH;
    int32_t ix = x0 + RENDER_WALL_SIZE;
    int32_t iy = y0 + RENDER_WALL_SIZE;

    // the post is wall only if one of the four edges meeting here is
    // inside an open room all four are open, so it must be floor
    vga_fill_rect(
        x0,
        y0,
        RENDER_WALL_SIZE,
        RENDER_WALL_SIZE,
        (maze_bitmap_wall_closed(maze, cell, MAZE_DIR_W)
         || maze_bitmap_wall_closed(maze, maze_pos_at(cx, cy - 1), MAZE_DIR_W)
         || maze_bitmap_wall_closed(maze, cell, MAZE_DIR_N)
         || maze_bitmap_wall_closed(maze, maze_pos_at(cx - 1, cy), MAZE_DIR_N))
            ? pal.wall
            : pal.floor
    );

    if (cx < maze->n_maze_cols)
        vga_fill_rect(
            ix,
            y0,
            RENDER_CELL_SIZE,
            RENDER_WALL_SIZE,
            maze_bitmap_wall_closed(maze, cell, MAZE_DIR_N) ? pal.wall
                                                            : pal.floor
        );

    if (cy < maze->n_maze_rows)
        vga_fill_rect(
            x0,
            iy,
            RENDER_WALL_SIZE,
            RENDER_CELL_SIZE,
            maze_bitmap_wall_closed(maze, cell, MAZE_DIR_W) ? pal.wall
                                                            : pal.floor
        );

    if (cx < maze->n_maze_cols && cy < maze->n_maze_rows) {
        maze_cell c = *maze_bitmap_cell_at(maze, cell);

        vga_fill_rect(ix, iy, RENDER_CELL_SIZE, RENDER_CELL_SIZE, pal.floor);

        if (c & MAZE_HOLE)
            vga_fill_circle(
                ix + RENDER_CELL_SIZE / 2,
                iy + RENDER_CELL_SIZE / 2,
                RENDER_CELL_SIZE / 2 - 1,
                pal.hole
            );
        else if (c & MAZE_GOAL)
            vga_fill_rect(ix, iy, RENDER_CELL_SIZE, RENDER_CELL_SIZE, pal.goal);
        else if (c & MAZE_START)
            vga_fill_rect(
                ix,
                iy,
                RENDER_CELL_SIZE,
                RENDER_CELL_SIZE,
                pal.start
            );
    }
}

// Written by: Philip and Mo
void render_board(const maze_bitmap_s *maze, render_origin org) {
    vga_clear(pal.surround);
    for (int32_t cy = 0; cy <= maze->n_maze_rows; cy++)
        for (int32_t cx = 0; cx <= maze->n_maze_cols; cx++)
            render_block(maze, org, maze_pos_at(cx, cy));
}

// Written by: Philip and Mo
void render_board_rect(
    const maze_bitmap_s *maze,
    render_origin org,
    irect_s area
) {
    int32_t x0 = area.x - org.x;
    int32_t y0 = area.y - org.y;
    int32_t x1 = x0 + area.w - 1;
    int32_t y1 = y0 + area.h - 1;

    if (x1 < 0 || y1 < 0)
        return;
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;

    int32_t cx0 = x0 / RENDER_CELL_PITCH;
    int32_t cy0 = y0 / RENDER_CELL_PITCH;
    int32_t cx1 = x1 / RENDER_CELL_PITCH;
    int32_t cy1 = y1 / RENDER_CELL_PITCH;
    if (cx1 > maze->n_maze_cols)
        cx1 = maze->n_maze_cols;
    if (cy1 > maze->n_maze_rows)
        cy1 = maze->n_maze_rows;

    for (int32_t cy = cy0; cy <= cy1; cy++)
        for (int32_t cx = cx0; cx <= cx1; cx++)
            render_block(maze, org, maze_pos_at(cx, cy));
}

// Written by: Philip and Mo
void render_ball(render_origin org, ivec2_s board_px) {
    int32_t px = org.x + board_px.x;
    int32_t py = org.y + board_px.y;
    int32_t r = RENDER_BALL_RADIUS;

    vga_fill_circle(px, py, r, pal.ball);
    vga_circle(px, py, r, pal.ball_mark);
    vga_mark_dirty((irect_s) { px - r, py - r, 2 * r + 1, 2 * r + 1 });
}
