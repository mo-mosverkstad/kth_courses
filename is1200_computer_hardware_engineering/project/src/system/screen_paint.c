#include "system/screen_paint.h"

#include <stdint.h>

#include "common.h"
#include "driver/vga.h"
#include "game_core/game_session.h"
#include "system/screen_state.h"
#include "ui/cover_layout.h"
#include "ui/custom_maze_config_layout.h"
#include "ui/menu_layout.h"

// Written by: Philip and Mo
void screen_paint_all(
    screen_painter paint,
    const screen_state_s *state,
    int32_t number
) {
    int32_t buffers = vga_buffer_count();
    for (int32_t i = 0; i < buffers; i++) {
        vga_begin_frame();
        // the whole screen is about to be repainted, so drop whatever this
        // buffer had outstanding: otherwise the next incremental frame would
        // erase a region that no longer needs it
        irect_s rect;
        (void)vga_stale_rect(&rect);
        paint(state, number);
        vga_show();
    }
}

// Written by: Philip and Mo
void screen_paint_cover(const screen_state_s *state, int32_t number) {
    (void)state;
    (void)number;
    cover_layout_render();
}

// Written by: Philip and Mo
void screen_paint_menu(const screen_state_s *state, int32_t number) {
    menu_layout_render(number, state->has_game);
}

// Written by: Philip and Mo
void screen_paint_width(const screen_state_s *state, int32_t number) {
    custom_maze_config_layout_render(
        1,
        number,
        state->pick_cols,
        SCREEN_MIN_COLS,
        GAME_MAX_COLS
    );
}

// Written by: Philip and Mo
void screen_paint_height(const screen_state_s *state, int32_t number) {
    custom_maze_config_layout_render(
        0,
        number,
        state->pick_cols,
        SCREEN_MIN_ROWS,
        GAME_MAX_ROWS
    );
}

// Written by: Philip and Mo
void screen_paint_board(const screen_state_s *state, int32_t number) {
    (void)number;
    game_session_render(&state->session);
}
