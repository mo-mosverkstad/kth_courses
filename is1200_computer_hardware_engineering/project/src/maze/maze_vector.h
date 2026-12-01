#ifndef MAZE_VECTOR_H
#define MAZE_VECTOR_H

#include "maze_types.h"
#include <stdint.h>

/*
 * A maze wall segment with position, length and direction
 */
typedef struct maze_vector_seg {
    maze_pos pos;
    uint8_t len;
    maze_dir dir;
} maze_vector_seg;

/*
 * A vectorized representation of maze grid containing wall segments and hole positions
 */
typedef struct maze_vector {
    const maze_vector_seg *segs; // segs array pointer (wall segment array)
    const maze_pos *holes; // holes array pointer (array of hole positions)
    const uint8_t *room_x; // room_x array pointer
    const uint8_t *room_y; // room_y array pointer

    int32_t nsegs;   // nsegs array length
    int32_t nholes;  // holes array length
    int32_t nroom_x; // room_x array length
    int32_t nroom_y; // room_y array length

    maze_pos start;
    maze_pos goal;

} maze_vector;

#endif