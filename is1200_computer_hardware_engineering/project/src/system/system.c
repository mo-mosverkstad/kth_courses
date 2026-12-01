#include "system/system.h"

#include <stdint.h>

#include "driver/sevenseg.h"
#include "game_core/game_session.h"
#include "input/input.h"
#include "system/screen_flow.h"
#include "system/screen_paint.h"
#include "system/screen_state.h"
#include "ui/cover_layout.h"
#include "ui/menu_layout.h"

static screen_state_s state = { 0 };

// Written by: Philip and Mo
void system_init(void) {
    state.has_game = false;
    state.level = 0;
    state.lives = 3;
    state.screen = SCREEN_COVER;
    state.dirty = true;
    state.request = SCREEN_REQ_NONE;
    state.shown = -1;
    state.pick_cols = menu_layout_size_cols(0);
    state.pick_rows = menu_layout_size_rows(0);
    sevenseg_clear();
    game_session_init(&state.session, state.pick_cols, state.pick_rows);
}

// Written by: Philip and Mo
static void render_frame_cover() {
    if (state.dirty) {
        screen_paint_all(screen_paint_cover, &state, 0);
        cover_ball_init(&state.splash_ball);
        state.dirty = false;
        return; // a full repaint has already used this tick's swaps
    }
    if (input_get()->confirm) {
        state.screen = SCREEN_MENU;
        state.dirty = true;
    } else {
        cover_layout_frame(&state.splash_ball);
    }
}

// Written by: Philip and Mo
static void render_frame_menu() {
    int32_t number = input_get()->nr_binary;
    if (state.dirty || number != state.shown) {
        screen_paint_all(screen_paint_menu, &state, number);
        state.shown = number;
        state.dirty = false;
    }
    if (input_get()->confirm && number <= menu_layout_last_code(state.has_game))
        screen_flow_menu_confirm(&state, number);
}

// Written by: Philip and Mo
static void render_frame_size(bool asking_width) {
    int32_t number = input_get()->nr_binary;
    if (state.dirty || number != state.shown) {
        screen_paint_all(
            asking_width ? screen_paint_width : screen_paint_height,
            &state,
            number
        );
        state.shown = number;
        state.dirty = false;
    }
    if (input_get()->confirm)
        screen_flow_size_confirm(&state, number, asking_width);
}

// Written by: Philip
static void system_update_hud(int32_t health, int32_t level) {
    char hud[7];
    hud[0] = 'H';
    hud[1] = (health >= 0 && health <= 9) ? ('0' + health) : '0';
    hud[2] = ' ';
    hud[3] = 'L';
    int32_t lvl = level + 1; // 1-indexed
    if (lvl > 99)
        lvl = 99;
    hud[4] = '0' + (lvl / 10);
    hud[5] = '0' + (lvl % 10);
    hud[6] = '\0';
    sevenseg_str(hud);
}

// Written by: Philip
static void render_frame_game() {
    if (input_get()->confirm) { // pause into the menu
        sevenseg_clear();
        state.has_game = 1;
        state.screen = SCREEN_MENU;
        state.dirty = true;
        return;
    }

    system_update_hud(state.lives, state.level);

    game_event_e events;
    if (input_get()->autosolve) {
        int32_t vx, vy;
        game_session_autosolve(&state.session, &vx, &vy);
        events = game_session_tick_velocity(&state.session, vx, vy);
    } else {
        int32_t tilt_x = input_get()->tilt_x;
        int32_t tilt_y = input_get()->tilt_y;
        events = game_session_tick(&state.session, tilt_x, tilt_y);
    }

    if (events & GAME_EVENT_HOLE) {
        state.lives--;
        if (state.lives <= 0) {
            // game over. return to cover screen
            sevenseg_clear();
            state.has_game = 0;
            state.screen = SCREEN_COVER;
            state.dirty = true;
            return;
        }
        system_update_hud(state.lives, state.level);
    }

    if (events & GAME_EVENT_COMPLETED) {
        state.level++;
        state.request = SCREEN_REQ_NEW;
    }
}

// Written by: Philip and Mo
void system_frame_render(void) {
    if (state.request != SCREEN_REQ_NONE)
        return; // system_loop() is busy with the board

    switch (state.screen) {
        case SCREEN_COVER: {
            render_frame_cover();
        } break;
        case SCREEN_MENU: {
            render_frame_menu();
        } break;
        case SCREEN_WIDTH:
        case SCREEN_HEIGHT: {
            render_frame_size(state.screen == SCREEN_WIDTH);
        } break;
        default: {
            render_frame_game();
        } break;
    }
}

// Written by: Mo
void system_loop(void) {
    if (state.request == SCREEN_REQ_NEW) {
        game_session_init(&state.session, state.pick_cols, state.pick_rows);
        game_session_load_level(&state.session, state.level);
        // every buffer, or the board alternates with the menu
        screen_paint_all(screen_paint_board, &state, 0);
        state.has_game = 1;
        state.screen = SCREEN_PLAY;
        state.request = SCREEN_REQ_NONE;
    } else if (state.request == SCREEN_REQ_REPAINT) {
        screen_paint_all(screen_paint_board, &state, 0);
        state.screen = SCREEN_PLAY;
        state.request = SCREEN_REQ_NONE;
    }
}
