#ifndef SCREEN_FLOW_H
#define SCREEN_FLOW_H

#include <stdint.h>

#include "system/screen_state.h"

/*
 * What a confirmed number means on each screen. These only move the state along;
 * painting is the caller's business, which is why nothing here touches the VGA.
 */

/* a preset size, custom entry, or resume/stop/back on a paused game */
void screen_flow_menu_confirm(screen_state_s *state, int32_t number);

/* a board dimension; asking_width selects which of the two steps is being answered */
void screen_flow_size_confirm(
    screen_state_s *state,
    int32_t number,
    int32_t asking_width
);

#endif
