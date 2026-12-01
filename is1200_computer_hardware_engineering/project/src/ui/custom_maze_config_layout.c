#include "ui/custom_maze_config_layout.h"

#include <stdint.h>

#include "driver/vga.h"

// Written by: Mo
void custom_maze_config_layout_render(
    int32_t asking_width,
    int32_t sw,
    int32_t chosen_cols,
    int32_t lo,
    int32_t hi
) {
    uint32_t bg = vga_rgb(0, 0, 64);
    uint32_t fg = vga_rgb(255, 255, 255);
    uint32_t bad = vga_rgb(255, 64, 64);
    int32_t asking_w = asking_width;

    vga_clear(bg);
    vga_text(10, 10, "CUSTOM", 3, fg);
    vga_text(
        10,
        60,
        asking_w ? "SET WIDTH IN CELLS" : "SET HEIGHT IN CELLS",
        1,
        fg
    );
    vga_text(10, 80, "ALLOWED:", 1, fg);
    vga_text_dec(60, 80, lo, 1, fg);
    vga_text(80, 80, "TO", 1, fg);
    vga_text_dec(100, 80, hi, 1, fg);
    if (!asking_w) {
        vga_text(10, 100, "WIDTH:", 1, fg);
        vga_text_dec(60, 100, chosen_cols, 1, fg);
    }
    vga_text(10, 130, "SWITCHES:", 1, fg);
    vga_text_dec(80, 130, sw, 2, fg);
    if (sw < lo || sw > hi)
        vga_text(10, 160, "OUT OF RANGE - BUTTON IGNORED", 1, bad);
    else
        vga_text(10, 160, "PRESS BUTTON TO CONFIRM", 1, fg);
}
