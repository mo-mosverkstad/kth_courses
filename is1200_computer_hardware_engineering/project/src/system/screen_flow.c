#include "system/screen_flow.h"

#include <stdint.h>

#include "game_core/game_session.h"
#include "system/screen_state.h"
#include "ui/menu_layout.h"

// Written by: Philip and Mo
void screen_flow_menu_confirm(screen_state_s *state, int32_t number) {
    if (number < MENU_LAYOUT_COUNT) {
        state->pick_cols = menu_layout_size_cols(number);
        state->pick_rows = menu_layout_size_rows(number);
        state->level = 0;
        state->lives = 3;
        state->request = SCREEN_REQ_NEW;
        return;
    }
    if (number == MENU_LAYOUT_COUNT) { // custom
        state->screen = SCREEN_WIDTH;
        state->dirty = true;
        return;
    }
    if (state->has_game) {
        if (number == 6) { // resume
            state->request = SCREEN_REQ_REPAINT;
        } else if (number == 7) { // discard the pending game
            state->has_game = 0;
            state->dirty = true;
        } else if (number == 8) {
            state->screen = SCREEN_COVER;
            state->dirty = true;
        }
        return;
    }
    if (number == 6) { // back, nothing pending
        state->screen = SCREEN_COVER;
        state->dirty = true;
    }
}

// Written by: Philip and Mo
void screen_flow_size_confirm(
    screen_state_s *state,
    int32_t number,
    int32_t asking_width
) {
    int32_t lo = asking_width ? SCREEN_MIN_COLS : SCREEN_MIN_ROWS;
    int32_t hi = asking_width ? GAME_MAX_COLS : GAME_MAX_ROWS;

    if (number < lo || number > hi)
        return; // out of range: the button does nothing

    if (asking_width) {
        state->pick_cols = number;
        state->screen = SCREEN_HEIGHT;
        state->dirty = true;
        return;
    }
    state->pick_rows = number;
    state->level = 0;
    state->lives = 3;
    state->request = SCREEN_REQ_NEW;
}
