#include "ui/cover_layout.h"

#include <stdint.h>

#include "driver/vga.h"

#define COVER_PF_X0 4
#define COVER_PF_Y0 150
#define COVER_PF_X1 315
#define COVER_PF_Y1 230

#define COVER_PF_W (COVER_PF_X1 - COVER_PF_X0 + 1)
#define COVER_PF_H (COVER_PF_Y1 - COVER_PF_Y0 + 1)

// Written by Mo
static void cover_playfield(void) {
    vga_fill_rect(
        COVER_PF_X0,
        COVER_PF_Y0,
        COVER_PF_W,
        COVER_PF_H,
        vga_rgb(0, 0, 0)
    );
    vga_rect(
        COVER_PF_X0,
        COVER_PF_Y0,
        COVER_PF_W,
        COVER_PF_H,
        vga_rgb(255, 255, 255)
    );
}

// Written by: Mo
void cover_layout_render(void) {
    uint32_t black = vga_rgb(0, 0, 0);
    uint32_t white = vga_rgb(255, 255, 255);
    uint32_t red = vga_rgb(255, 0, 0);
    uint32_t green = vga_rgb(0, 255, 0);
    uint32_t blue = vga_rgb(0, 0, 255);
    uint32_t yellow = vga_rgb(255, 255, 0);
    uint32_t cyan = vga_rgb(0, 255, 255);
    uint32_t magenta = vga_rgb(255, 0, 255);
    uint32_t grey = vga_rgb(128, 128, 128);
    uint32_t orange = vga_rgb(255, 128, 0);
    uint32_t bg = vga_rgb(0, 0, 64);
    uint32_t bar[8];
    int32_t w = vga_width();
    int32_t h = vga_height();
    int32_t i, j, x;

    bar[0] = white;
    bar[1] = yellow;
    bar[2] = cyan;
    bar[3] = green;
    bar[4] = magenta;
    bar[5] = red;
    bar[6] = blue;
    bar[7] = grey;

    vga_clear(bg);

    // colour bars: 8 vertical bands across the top 24 rows
    for (i = 0; i < 8; i++) {
        x = (w * i) / 8;
        vga_fill_rect(x, 0, (w * (i + 1)) / 8 - x, 24, bar[i]);
    }

    // 8x8 checkerboard of 4x4 cells
    for (i = 0; i < 8; i++)
        for (j = 0; j < 8; j++)
            vga_fill_rect(
                8 + j * 4,
                30 + i * 4,
                4,
                4,
                ((i + j) & 1) ? white : black
            );

    // rectangles
    vga_fill_rect(54, 32, 44, 28, orange);
    vga_rect(52, 30, 48, 32, white);

    // two long diagonals, the worst case for the line rasteriser
    vga_line(104, 26, w - 5, 146, magenta);
    vga_line(w - 5, 26, 104, 146, magenta);

    // concentric circles
    vga_fill_circle(150, 82, 28, blue);
    vga_circle(150, 82, 28, white);
    vga_circle(150, 82, 18, yellow);
    vga_circle(150, 82, 8, red);

    // ellipses
    vga_fill_ellipse(250, 46, 40, 16, red);
    vga_ellipse(250, 46, 40, 16, white);
    vga_ellipse(250, 108, 58, 20, green);
    vga_ellipse(250, 108, 22, 36, yellow);

    // line fan
    for (i = 0; i <= 8; i++)
        vga_line(8, 144, 8 + i * 10, 64, cyan);
    for (i = 0; i <= 8; i++)
        vga_line(8, 144, 88, 144 - i * 10, cyan);

    cover_playfield();

    // full-screen border
    vga_rect(0, 0, w, h, white);

    // corner markers
    vga_fill_rect(1, 1, 6, 6, red);
    vga_fill_rect(w - 7, 1, 6, 6, green);
    vga_fill_rect(1, h - 7, 6, 6, blue);
    vga_fill_rect(w - 7, h - 7, 6, 6, yellow);
}

#define COVER_BALL_R 9

// Written by: Mo
void cover_ball_init(cover_ball_s *ball) {
    ball->x = 60;
    ball->y = 190;
    ball->dx = 3;
    ball->dy = 2;
}

// Written by: Mo
static void cover_ball_step(cover_ball_s *ball) {
    ball->x += ball->dx;
    ball->y += ball->dy;
    if (ball->x - COVER_BALL_R < COVER_PF_X0 + 1) {
        ball->x = COVER_PF_X0 + 1 + COVER_BALL_R;
        ball->dx = -ball->dx;
    }
    if (ball->x + COVER_BALL_R > COVER_PF_X1 - 1) {
        ball->x = COVER_PF_X1 - 1 - COVER_BALL_R;
        ball->dx = -ball->dx;
    }
    if (ball->y - COVER_BALL_R < COVER_PF_Y0 + 1) {
        ball->y = COVER_PF_Y0 + 1 + COVER_BALL_R;
        ball->dy = -ball->dy;
    }
    if (ball->y + COVER_BALL_R > COVER_PF_Y1 - 1) {
        ball->y = COVER_PF_Y1 - 1 - COVER_BALL_R;
        ball->dy = -ball->dy;
    }
}

/*
 * Repaint the whole playfield for each frame, rather than removing the ball
 */
// Written by: Mo
void cover_layout_frame(cover_ball_s *ball) {
    uint32_t white = vga_rgb(255, 255, 255);
    uint32_t red = vga_rgb(255, 0, 0);
    int32_t r = COVER_BALL_R;

    vga_begin_frame();
    cover_playfield();

    cover_ball_step(ball);
    vga_fill_circle(ball->x, ball->y, r, white);
    vga_circle(ball->x, ball->y, r, red);
    vga_line(ball->x - r, ball->y, ball->x + r, ball->y, red);
    vga_line(ball->x, ball->y - r, ball->x, ball->y + r, red);

    vga_show();
}
