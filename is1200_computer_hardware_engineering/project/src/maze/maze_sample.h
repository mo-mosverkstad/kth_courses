#ifndef MAZE_SAMPLE_H
#define MAZE_SAMPLE_H

#include <stdint.h>

#include "maze/maze.h"
#include "maze/maze_types.h"
#include "maze/maze_vector.h"

// Sample board in vector form

static const maze_vector_seg SAMPLE_SEGS[] = {
    { { 2, 3 },   2,  MAZE_DIR_S },
    { { 6, 3 },   9,  MAZE_DIR_S },
    { { 17, 3 },  9,  MAZE_DIR_S },
    { { 30, 3 },  6,  MAZE_DIR_S },
    { { 38, 3 },  1,  MAZE_DIR_S },

    { { 0, 7 },   2,  MAZE_DIR_S },
    { { 6, 7 },   4,  MAZE_DIR_S },
    { { 12, 7 },  24, MAZE_DIR_S },
    { { 38, 7 },  1,  MAZE_DIR_S },

    { { 2, 10 },  11, MAZE_DIR_S },
    { { 19, 10 }, 3,  MAZE_DIR_S },
    { { 24, 10 }, 6,  MAZE_DIR_S },
    { { 32, 10 }, 1,  MAZE_DIR_S },
    { { 35, 10 }, 1,  MAZE_DIR_S },
    { { 38, 10 }, 1,  MAZE_DIR_S },

    { { 0, 13 },  8,  MAZE_DIR_S },
    { { 12, 13 }, 3,  MAZE_DIR_S },
    { { 17, 13 }, 11, MAZE_DIR_S },
    { { 30, 13 }, 2,  MAZE_DIR_S },
    { { 34, 13 }, 2,  MAZE_DIR_S },
    { { 38, 13 }, 1,  MAZE_DIR_S },

    { { 2, 16 },  6,  MAZE_DIR_S },
    { { 14, 16 }, 11, MAZE_DIR_S },
    { { 27, 16 }, 7,  MAZE_DIR_S },
    { { 36, 16 }, 3,  MAZE_DIR_S },

    { { 2, 18 },  13, MAZE_DIR_S },
    { { 17, 18 }, 4,  MAZE_DIR_S },
    { { 23, 18 }, 7,  MAZE_DIR_S },
    { { 32, 18 }, 5,  MAZE_DIR_S },

    { { 2, 20 },  6,  MAZE_DIR_S },
    { { 10, 20 }, 7,  MAZE_DIR_S },
    { { 19, 20 }, 9,  MAZE_DIR_S },
    { { 32, 20 }, 2,  MAZE_DIR_S },
    { { 36, 20 }, 3,  MAZE_DIR_S },

    { { 4, 23 },  8,  MAZE_DIR_S },
    { { 14, 23 }, 14, MAZE_DIR_S },
    { { 30, 23 }, 7,  MAZE_DIR_S },

    { { 6, 26 },  4,  MAZE_DIR_S },
    { { 12, 26 }, 3,  MAZE_DIR_S },
    { { 19, 26 }, 1,  MAZE_DIR_S },
    { { 22, 26 }, 4,  MAZE_DIR_S },
    { { 28, 26 }, 2,  MAZE_DIR_S },
    { { 32, 26 }, 1,  MAZE_DIR_S },
    { { 35, 26 }, 1,  MAZE_DIR_S },
    { { 38, 26 }, 1,  MAZE_DIR_S },

    { { 1, 0 },   5,  MAZE_DIR_E },
    { { 1, 7 },   1,  MAZE_DIR_E },
    { { 1, 10 },  1,  MAZE_DIR_E },
    { { 1, 13 },  1,  MAZE_DIR_E },
    { { 1, 16 },  1,  MAZE_DIR_E },
    { { 1, 19 },  8,  MAZE_DIR_E },

    { { 3, 0 },   2,  MAZE_DIR_E },
    { { 3, 4 },   7,  MAZE_DIR_E },
    { { 3, 13 },  2,  MAZE_DIR_E },
    { { 3, 21 },  1,  MAZE_DIR_E },
    { { 3, 24 },  5,  MAZE_DIR_E },

    { { 5, 0 },   1,  MAZE_DIR_E },
    { { 5, 3 },   2,  MAZE_DIR_E },
    { { 5, 7 },   1,  MAZE_DIR_E },
    { { 5, 10 },  2,  MAZE_DIR_E },
    { { 5, 14 },  3,  MAZE_DIR_E },
    { { 5, 21 },  1,  MAZE_DIR_E },
    { { 5, 26 },  1,  MAZE_DIR_E },

    { { 9, 0 },   1,  MAZE_DIR_E },
    { { 9, 3 },   3,  MAZE_DIR_E },
    { { 9, 8 },   11, MAZE_DIR_E },
    { { 9, 21 },  4,  MAZE_DIR_E },
    { { 9, 27 },  2,  MAZE_DIR_E },

    { { 11, 0 },  2,  MAZE_DIR_E },
    { { 11, 4 },  5,  MAZE_DIR_E },
    { { 11, 11 }, 1,  MAZE_DIR_E },
    { { 11, 14 }, 3,  MAZE_DIR_E },
    { { 11, 21 }, 1,  MAZE_DIR_E },
    { { 11, 24 }, 1,  MAZE_DIR_E },

    { { 14, 2 },  2,  MAZE_DIR_E },
    { { 14, 6 },  9,  MAZE_DIR_E },
    { { 14, 17 }, 2,  MAZE_DIR_E },
    { { 14, 23 }, 4,  MAZE_DIR_E },

    { { 16, 0 },  4,  MAZE_DIR_E },
    { { 16, 6 },  2,  MAZE_DIR_E },
    { { 16, 10 }, 5,  MAZE_DIR_E },
    { { 16, 19 }, 3,  MAZE_DIR_E },
    { { 16, 24 }, 1,  MAZE_DIR_E },
    { { 16, 27 }, 2,  MAZE_DIR_E },

    { { 19, 2 },  4,  MAZE_DIR_E },
    { { 19, 8 },  3,  MAZE_DIR_E },
    { { 19, 13 }, 1,  MAZE_DIR_E },
    { { 19, 16 }, 1,  MAZE_DIR_E },
    { { 19, 19 }, 3,  MAZE_DIR_E },
    { { 19, 24 }, 3,  MAZE_DIR_E },

    { { 23, 2 },  3,  MAZE_DIR_E },
    { { 23, 7 },  1,  MAZE_DIR_E },
    { { 23, 10 }, 1,  MAZE_DIR_E },
    { { 23, 13 }, 6,  MAZE_DIR_E },
    { { 23, 23 }, 1,  MAZE_DIR_E },
    { { 23, 26 }, 3,  MAZE_DIR_E },

    { { 27, 2 },  6,  MAZE_DIR_E },
    { { 27, 10 }, 5,  MAZE_DIR_E },
    { { 27, 21 }, 6,  MAZE_DIR_E },

    { { 29, 0 },  6,  MAZE_DIR_E },
    { { 29, 8 },  1,  MAZE_DIR_E },
    { { 29, 13 }, 4,  MAZE_DIR_E },
    { { 29, 19 }, 6,  MAZE_DIR_E },

    { { 31, 0 },  1,  MAZE_DIR_E },
    { { 31, 3 },  3,  MAZE_DIR_E },
    { { 31, 8 },  6,  MAZE_DIR_E },
    { { 31, 16 }, 3,  MAZE_DIR_E },
    { { 31, 21 }, 6,  MAZE_DIR_E },

    { { 35, 2 },  4,  MAZE_DIR_E },
    { { 35, 8 },  7,  MAZE_DIR_E },
    { { 35, 19 }, 2,  MAZE_DIR_E },
    { { 35, 23 }, 1,  MAZE_DIR_E },
    { { 35, 26 }, 3,  MAZE_DIR_E },
};

static const maze_pos SAMPLE_HOLES[] = {
    { 3,  0  },
    { 21, 1  },
    { 1,  2  },
    { 24, 2  },
    { 5,  4  },
    { 30, 4  },
    { 23, 5  },
    { 21, 6  },
    { 27, 6  },
    { 35, 6  },
    { 27, 8  },
    { 37, 8  },
    { 16, 9  },
    { 19, 9  },
    { 28, 11 },
    { 35, 11 },
    { 0,  13 },
    { 24, 13 },
    { 27, 13 },
    { 31, 13 },
    { 34, 13 },
    { 2,  14 },
    { 18, 14 },
    { 24, 15 },
    { 5,  16 },
    { 31, 16 },
    { 23, 17 },
    { 35, 17 },
    { 29, 19 },
    { 16, 21 },
    { 22, 22 },
    { 34, 22 },
    { 12, 24 },
    { 17, 24 },
    { 8,  26 },
    { 11, 26 },
    { 18, 26 },
    { 23, 27 },
    { 18, 28 },
    { 35, 28 }
};

static const uint8_t SAMPLE_ROOM_X[] = { 0,  2,  4,  6,  10, 12, 15, 17,
                                         20, 24, 28, 30, 32, 36, 39 };

static const uint8_t SAMPLE_ROOM_Y[] = {
    0, 4, 8, 11, 14, 17, 19, 21, 24, 27, 29
};

static const maze_vector SAMPLE = {
    .segs = SAMPLE_SEGS,
    .nsegs = (int32_t)(sizeof SAMPLE_SEGS / sizeof SAMPLE_SEGS[0]),

    .holes = SAMPLE_HOLES,
    .nholes = (int32_t)(sizeof SAMPLE_HOLES / sizeof SAMPLE_HOLES[0]),

    .room_x = SAMPLE_ROOM_X,
    .nroom_x = (int32_t)(sizeof SAMPLE_ROOM_X / sizeof SAMPLE_ROOM_X[0]) - 1,

    .room_y = SAMPLE_ROOM_Y,
    .nroom_y = (int32_t)(sizeof SAMPLE_ROOM_Y / sizeof SAMPLE_ROOM_Y[0]) - 1,

    .start = { .x = 0,  .y = 1  },
    .goal = { .x = 37, .y = 27 }
};

#endif