#ifndef COMMON_UTIL_H
#define COMMON_UTIL_H

#include <stdint.h>

static inline int32_t clamp_i32(int32_t val, int32_t min, int32_t max) {
    if (val < min)
        return min;
    if (val > max)
        return max;
    return val;
}

typedef struct {
    int32_t x;
    int32_t y;
} ivec2_s;

static inline ivec2_s ivec2(int32_t x, int32_t y) {
    ivec2_s v = { x, y };
    return v;
}

typedef struct {
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
} irect_s;

static inline irect_s irect(int32_t x, int32_t y, int32_t w, int32_t h) {
    irect_s r = { x, y, w, h };
    return r;
}

// 24 bits integer. 8 bits fractional
#define FP_SHIFT 8
#define FP_SCALE (1 << FP_SHIFT)

typedef int32_t fix24_8;

static inline fix24_8 fp_from_int(int32_t val) {
    return (fix24_8)(val << FP_SHIFT);
}

static inline int32_t fp_to_int(fix24_8 val) {
    return (int32_t)(val >> FP_SHIFT);
}

// Integer square root: returns floor(sqrt(n)) for n >= 0
// https://en.wikipedia.org/wiki/Integer_square_root#Using_bitwise_operations
static inline uint32_t sqrt_u32(uint32_t x) {
    uint32_t op = x;
    uint32_t res = 0;
    // Start at highest power of 4 fitting in uint32_t
    uint32_t one = 1u << 30;
    // Align "one" down to the highest power of 4 <= x
    while (one > op) {
        one >>= 2;
    }
    while (one != 0) {
        uint32_t dltasqr = res + one;
        if (op >= dltasqr) {
            op -= dltasqr;
            res += one << 1;
        }
        res >>= 1;
        one >>= 2;
    }
    return res;
}

#endif
