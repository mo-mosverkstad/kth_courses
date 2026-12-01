#include "ui/menu_layout.h"

#include <stdint.h>

#include "driver/vga.h"

// Written by: Philip and Mo
int32_t menu_layout_size_cols(int32_t i) {
    return MENU_LAYOUTS[i].cols;
}
// Written by: Philip and Mo
int32_t menu_layout_size_rows(int32_t i) {
    return MENU_LAYOUTS[i].rows;
}

// Written by: Philip and Mo
int32_t menu_layout_last_code(int32_t has_game) {
    return has_game ? 8 : 6;
}

// Written by: Mo
static void menu_row(int32_t y, int32_t code, const char *label, int32_t sel) {
    uint32_t on = vga_rgb(255, 255, 0);
    uint32_t off = vga_rgb(170, 170, 170);
    uint32_t c = sel ? on : off;

    if (sel)
        vga_text(10, y, ">", 1, on);
    vga_text_dec(22, y, code, 1, c);
    vga_text(40, y, label, 1, c);
}

// Written by: Philip and Mo
void menu_layout_render(int32_t sw, int32_t has_game) {
    uint32_t bg = vga_rgb(0, 0, 64);
    uint32_t title = vga_rgb(255, 255, 255);
    uint32_t bad = vga_rgb(255, 64, 64);
    int32_t i, y = 40;

    vga_clear(bg);
    vga_text(10, 10, "MAZE", 3, title);
    vga_text(120, 16, "SELECT WITH SWITCHES", 1, title);

    for (i = 0; i < 5; i++) {
        menu_row(y, i, MENU_LAYOUTS[i].name, sw == i);
        y += 11;
    }
    menu_row(y, 5, "CUSTOM", sw == 5);
    y += 11;
    if (has_game) {
        menu_row(y, 6, "RESUME", sw == 6);
        y += 11;
        menu_row(y, 7, "STOP GAME", sw == 7);
        y += 11;
        menu_row(y, 8, "BACK", sw == 8);
    } else {
        menu_row(y, 6, "BACK", sw == 6);
    }

    vga_text(10, 215, "SWITCHES:", 1, title);
    vga_text_dec(70, 215, sw, 1, title);
    if (sw > menu_layout_last_code(has_game))
        vga_text(110, 215, "UNDEFINED - BUTTON IGNORED", 1, bad);
    else
        vga_text(110, 215, "PRESS BUTTON TO CONFIRM", 1, title);
}
