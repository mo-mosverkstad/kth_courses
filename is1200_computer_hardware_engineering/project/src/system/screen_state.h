#ifndef SCREEN_STATE_H
#define SCREEN_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "game_core/game_session.h"
#include "ui/cover_layout.h"

// smallest board worth playing; the largest comes from what the screen can draw
#define SCREEN_MIN_COLS 8
#define SCREEN_MIN_ROWS 8

// the screens, mostly in the order they are reached
typedef enum {
    SCREEN_COVER = 0,
    SCREEN_MENU,
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    SCREEN_PLAY,
} screen_id_e;

/// Deferred work too heavy for the frame handler, handled by system_loop().
typedef enum {
    SCREEN_REQ_NONE = 0,
    SCREEN_REQ_NEW,
    SCREEN_REQ_REPAINT,
} screen_req_e;

/**
 * Everything the screen flow remembers.
 */
typedef struct screen_state_s {
    screen_id_e screen;
    screen_req_e request;
    int32_t shown; // Input number the screen was drawn for (-1 if invalid)
    bool dirty;    // Frame needs full repaint
    bool has_game; // Active game exists and is paused

    int32_t pick_cols; // Size chosen for the next board
    int32_t pick_rows;
    int32_t level; // Board index / RNG seed
    int32_t lives; // Remaining player lives

    game_session_s session;   // the one playthrough this program has
    cover_ball_s splash_ball; // the bouncing ball on the splash screen
} screen_state_s;

#endif
