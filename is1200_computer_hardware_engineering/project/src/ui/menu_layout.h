#ifndef MENU_LAYOUT_H
#define MENU_LAYOUT_H
#include <stdint.h>

typedef struct menu_layout_s {
    const char *name;
    uint8_t cols;
    uint8_t rows;
} menu_layout_s;
static const menu_layout_s MENU_LAYOUTS[] = {
    { "BEGINNER", 11, 9  },
    { "EASY",     17, 13 },
    { "MEDIUM",   23, 17 },
    { "HARD",     31, 23 },
    { "EXPERT",   39, 29 },
};
#define MENU_LAYOUT_COUNT (sizeof(MENU_LAYOUTS) / sizeof(MENU_LAYOUTS[0]))

// the five presets, all within the 39x29 the screen holds at 8 px per cell
int32_t menu_layout_size_cols(int32_t i);
int32_t menu_layout_size_rows(int32_t i);

// highest valid code: 6 with no game pending, 8 when one is paused
int32_t menu_layout_last_code(int32_t has_game);

void menu_layout_render(int32_t sw, int32_t has_game);

#endif
