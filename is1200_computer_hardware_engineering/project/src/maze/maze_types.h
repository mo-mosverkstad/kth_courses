#ifndef MAZE_TYPES_H
#define MAZE_TYPES_H

#include <stdint.h>

/* 
 * Maze position type (2 bytes) with x and y grid coordinates
 */
typedef struct maze_pos {
    uint8_t x;
    uint8_t y;
} maze_pos;

// Written by: Mo
static inline maze_pos maze_pos_at(int32_t x, int32_t y) {
    maze_pos pos = { (uint8_t)x, (uint8_t)y };
    return pos;
}

/*
 * Room lattice coordinate (2 bytes), counted in rooms rather than cells
 */
typedef struct room_pos {
    uint8_t x;
    uint8_t y;
} room_pos;

// Written by: Mo
static inline room_pos room_pos_at(int32_t x, int32_t y) {
    room_pos pos = { (uint8_t)x, (uint8_t)y };
    return pos;
}

/*
 * Direction type (1 byte)
 * 0: North
 * 1: East
 * 2: South
 * 3: West
 * 255: No direction
 * Other: Invalid
 */
typedef uint8_t maze_dir;

enum {
    MAZE_DIR_N = (maze_dir)0,
    MAZE_DIR_E = (maze_dir)1,
    MAZE_DIR_S = (maze_dir)2,
    MAZE_DIR_W = (maze_dir)3,
    MAZE_NO_DIR = (maze_dir)0xff,
};

/*
 * x coordinate change for given direction
 * int8_t MAZE_DX[maze_dir DIRECTION]
 */
static const int8_t MAZE_DX[4] = { 0, 1, 0, -1 };

/*
 * y coordinate change for given direction
 * int8_t MAZE_DX[maze_dir DIRECTION]
 */
static const int8_t MAZE_DY[4] = { -1, 0, 1, 0 };

#endif