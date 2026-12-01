#ifndef CUSTOM_MAZE_CONFIG_LAYOUT_H
#define CUSTOM_MAZE_CONFIG_LAYOUT_H
#include <stdint.h>

// asking_width selects (!=0) if width is currently being selected
// or (=0) height being selected
// chosen_cols is echoed back when the given width/height value is being entered
void custom_maze_config_layout_render(
    int32_t asking_width,
    int32_t sw,
    int32_t chosen_cols,
    int32_t lo,
    int32_t hi
);

#endif
