#include "vga.h"

typedef struct {
    // R/(W). Address of the buffer being shown. Write triggers buffer swap
    volatile uint32_t buffer;
    // R/W.   Address of the buffer to show next
    volatile uint32_t backbuffer;
    // R.     Packed resolution: [31:16] height, [15:0] width
    volatile uint32_t resolution;
    // R.     Status register
    // Packed bits meaning:
    // S [0] Swap: 0 when swap is done, else 1
    // A [1] Addressing mode: 0 (X,Y), or 1 (consecutive)
    // B [7:4] number of bytes of color
    // n [23:16] Width of X coordinate address
    // m [31:24] Width of Y coordinate address
    volatile uint32_t status;
} vga_reg_s;

#define VGA_REGS ((volatile vga_reg_s *)VGA_BASE)

#define VGA_STATUS_SWAP_BUSY 0x1u
#define VGA_MAX_BUFFERS 2

typedef struct {
    // Hardware configuration (latched at init)
    int32_t width;
    int32_t height;
    uint8_t bytes_per_pixel;
    bool consecutive;
    uint8_t x_shift;
    bool double_buffered;
    bool swap_pending;

    // Buffer addresses & tracking
    uint32_t buffer_addrs[VGA_MAX_BUFFERS];
    uint8_t cur_buf_idx;

    // Damage tracking
    irect_s dirty[VGA_MAX_BUFFERS];
} vga_driver_s;

static vga_driver_s g_vga = {
    .width = VGA_DEFAULT_W,
    .height = VGA_DEFAULT_H,
    .bytes_per_pixel = 1,
    .buffer_addrs = { VGA_BUF_BASE, VGA_BUF_BASE },
    .cur_buf_idx = 0,
};

// Written by: Philip and Mo
static void dirty_reset(void) {
    for (int32_t i = 0; i < VGA_MAX_BUFFERS; i++) {
        // w = 0 means "nothing stale"
        g_vga.dirty[i] = (irect_s) { 0 };
    }
}

// Written by: Philip and Mo
static inline void wait_for_swap(void) {
    while (VGA_REGS->status & VGA_STATUS_SWAP_BUSY)
        ;
}

// Written by: Philip and Mo
static inline void request_swap(void) {
    // Any write = swap request next vblank
    VGA_REGS->buffer = 1;
}

// Written by: Philip and Mo
void vga_init(void) {
    uint32_t resolution = VGA_REGS->resolution;
    int32_t width = (int32_t)(resolution & 0xFFFFu);
    int32_t height = (int32_t)((resolution >> 16) & 0xFFFFu);
    if (width <= 0 || width > 2048 || height <= 0 || height > 2048) {
        width = VGA_DEFAULT_W;
        height = VGA_DEFAULT_H;
    }
    g_vga.width = width;
    g_vga.height = height;

    uint32_t status = VGA_REGS->status;

    g_vga.consecutive = ((status >> 1) & 0x01u) != 0;

    uint8_t bpp = (uint8_t)((status >> 4) & 0x0Fu);
    g_vga.bytes_per_pixel = (bpp >= 1 && bpp <= 4) ? bpp : 1;

    int32_t x_shift = (int32_t)((status >> 16) & 0xFFu);
    if (x_shift < 1 || x_shift > 16) {
        x_shift = 0;
        while ((1u << x_shift) < (uint32_t)width) {
            x_shift++;
        }
    }
    g_vga.x_shift = (uint8_t)x_shift;

    uint32_t row_bytes = g_vga.consecutive
        ? (uint32_t)width * (uint32_t)g_vga.bytes_per_pixel
        : ((uint32_t)g_vga.bytes_per_pixel << g_vga.x_shift);
    uint32_t frame_bytes = row_bytes * (uint32_t)height;

    g_vga.double_buffered = !VGA_FORCE_SINGLE_BUFFER && frame_bytes != 0
        && (2u * frame_bytes <= VGA_BUF_SIZE);
    g_vga.swap_pending = false;

    g_vga.buffer_addrs[0] = VGA_BUF_BASE;
    g_vga.buffer_addrs[1] = g_vga.double_buffered ? VGA_BUF_BASE + frame_bytes
                                                  : VGA_BUF_BASE;
    g_vga.cur_buf_idx = g_vga.double_buffered ? 1 : 0;

    VGA_REGS->backbuffer = g_vga.buffer_addrs[0];
    request_swap();
    wait_for_swap();
    VGA_REGS->backbuffer = g_vga.buffer_addrs[1];

    dirty_reset();
}

// clang-format off
// Written by: Philip and Mo
int32_t vga_width(void) { return g_vga.width; }
// Written by: Philip and Mo
int32_t vga_height(void) { return g_vga.height; }
// Written by: Philip and Mo
int32_t vga_buffer_count(void) { return g_vga.double_buffered ? 2 : 1; }
// clang-format on

// Written by: Philip and Mo
uint32_t vga_rgb(uint32_t r, uint32_t g, uint32_t b) {
    // clang-format off
    switch (g_vga.bytes_per_pixel) {
        case 1: // 8-bit RGB 3:3:2 (R[7:5], G[4:2], B[1:0])
            return (r & 0xE0u) | ((g & 0xE0u) >> 3) | ((b & 0xC0u) >> 6);
        case 2: // 16-bit RGB 5:6:5 (R[15:11], G[10:5], B[4:0])
            return ((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | ((b & 0xF8u) >> 3);
        case 3: // 24-bit RGB 8:8:8 (R[23:16], G[15:8], B[7:0])
        case 4: // 32-bit XRGB 8:8:8:8 (X[31:24]=0x00, R[23:16], G[15:8], B[7:0])
        default:
            return ((r & 0xFFu) << 16) | ((g & 0xFFu) << 8) | (b & 0xFFu);
    }
    // clang-format on
}

// Written by: Philip and Mo
void vga_begin_frame(void) {
    if (!g_vga.double_buffered || !g_vga.swap_pending) {
        return;
    }
    wait_for_swap();
    // Hardware swap executed; toggle index to match the active back buffer
    g_vga.cur_buf_idx ^= 1;
    g_vga.swap_pending = false;
}

// Written by: Philip and Mo
void vga_show(void) {
    if (!g_vga.double_buffered)
        return;
    request_swap();
    g_vga.swap_pending = true;
}

// Written by: Philip and Mo
void vga_mark_dirty(irect_s rect) {
    irect_s *d = &g_vga.dirty[g_vga.cur_buf_idx];

    if (rect.w <= 0 || rect.h <= 0)
        return;

    if (d->w <= 0 || d->h <= 0) {
        *d = rect;
        return;
    }

    // Expand dirty rectangle to cover both previously dirty and newly dirty
    int32_t x1 = (rect.x < d->x) ? rect.x : d->x;
    int32_t y1 = (rect.y < d->y) ? rect.y : d->y;
    int32_t x2 = ((rect.x + rect.w) > (d->x + d->w)) ? (rect.x + rect.w)
                                                     : (d->x + d->w);
    int32_t y2 = ((rect.y + rect.h) > (d->y + d->h)) ? (rect.y + rect.h)
                                                     : (d->y + d->h);
    d->x = x1;
    d->y = y1;
    d->w = x2 - x1;
    d->h = y2 - y1;
}

// Written by: Philip and Mo
bool vga_stale_rect(irect_s *out_rect) {
    irect_s *d = &g_vga.dirty[g_vga.cur_buf_idx];

    if (d->w <= 0 || d->h <= 0)
        return false; // this buffer has nothing left over to clean up

    *out_rect = (irect_s) {
        .x = d->x,
        .y = d->y,
        .w = d->w,
        .h = d->h,
    };
    *d = (irect_s) { 0 }; // Clear dirty. Consumed and caller about to repaint
    return true;
}

// Written by: Philip and Mo
static inline volatile void *pixel_addr(int32_t x, int32_t y) {
    uint32_t pixel_idx = g_vga.consecutive
        ? ((uint32_t)y * (uint32_t)g_vga.width + (uint32_t)x)
        : (((uint32_t)y << g_vga.x_shift) + (uint32_t)x);
    uint32_t offset = pixel_idx * (uint32_t)g_vga.bytes_per_pixel;
    return (volatile void *)(g_vga.buffer_addrs[g_vga.cur_buf_idx] + offset);
}

// Written by: Philip and Mo
static inline void put_raw(int32_t x, int32_t y, uint32_t color) {
    volatile void *pix = pixel_addr(x, y);
    switch (g_vga.bytes_per_pixel) {
        case 1:
            *(volatile uint8_t *)pix = (uint8_t)color;
            break;
        case 2:
            *(volatile uint16_t *)pix = (uint16_t)color;
            break;
        case 3: {
            ((volatile uint8_t *)pix)[0] = (uint8_t)color;
            ((volatile uint8_t *)pix)[1] = (uint8_t)(color >> 8);
            ((volatile uint8_t *)pix)[2] = (uint8_t)(color >> 16);
            break;
        }
        case 4:
        default:
            *(volatile uint32_t *)pix = color;
            break;
    }
}

// Written by: Philip and Mo
void vga_pixel(int32_t x, int32_t y, uint32_t color) {
    if (x < 0 || y < 0 || x >= g_vga.width || y >= g_vga.height) {
        return;
    }
    put_raw(x, y, color);
}

// Written by: Philip and Mo
void vga_hline(int32_t x0, int32_t x1, int32_t y, uint32_t color) {
    if (y < 0 || y >= g_vga.height) {
        return;
    }
    if (x0 > x1) {
        int32_t tmp = x0;
        x0 = x1;
        x1 = tmp;
    }
    if (x1 < 0 || x0 >= g_vga.width) {
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (x1 >= g_vga.width) {
        x1 = g_vga.width - 1;
    }

    for (int32_t x = x0; x <= x1; x++) {
        put_raw(x, y, color);
    }
}

// Written by: Philip and Mo
void vga_vline(int32_t x, int32_t y0, int32_t y1, uint32_t color) {
    if (x < 0 || x >= g_vga.width) {
        return;
    }
    if (y0 > y1) {
        int32_t tmp = y0;
        y0 = y1;
        y1 = tmp;
    }
    if (y1 < 0 || y0 >= g_vga.height) {
        return;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (y1 >= g_vga.height) {
        y1 = g_vga.height - 1;
    }

    for (int32_t y = y0; y <= y1; y++) {
        put_raw(x, y, color);
    }
}

/* Bresenham, all octants */
// Written by: Philip and Mo
void vga_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color) {
    int32_t dx = x1 - x0;
    int32_t dy = y1 - y0;
    int32_t sx = (dx < 0) ? -1 : 1;
    int32_t sy = (dy < 0) ? -1 : 1;
    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;

    if (dy == 0) {
        vga_hline(x0, x1, y0, color);
        return;
    }
    if (dx == 0) {
        vga_vline(x0, y0, y1, color);
        return;
    }

    int32_t err = dx - dy;
    for (;;) {
        vga_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int32_t e2 = err << 1;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

// Written by: Philip and Mo
void vga_fill_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color) {
    for (int32_t yy = y; yy < y + h; yy++) {
        vga_hline(x, x + w - 1, yy, color);
    }
}

// Written by: Philip and Mo
void vga_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color) {
    if (w <= 0 || h <= 0) {
        return;
    }
    vga_hline(x, x + w - 1, y, color);
    vga_hline(x, x + w - 1, y + h - 1, color);
    vga_vline(x, y, y + h - 1, color);
    vga_vline(x + w - 1, y, y + h - 1, color);
}

// Written by: Philip and Mo
void vga_clear(uint32_t color) {
    vga_fill_rect(0, 0, g_vga.width, g_vga.height, color);
}

// Written by: Philip and Mo
void vga_circle(int32_t cx, int32_t cy, int32_t r, uint32_t color) {
    if (r < 0) {
        return;
    }
    int32_t x = r, y = 0, err = 1 - r;

    while (x >= y) {
        vga_pixel(cx + x, cy + y, color);
        vga_pixel(cx + y, cy + x, color);
        vga_pixel(cx - y, cy + x, color);
        vga_pixel(cx - x, cy + y, color);
        vga_pixel(cx - x, cy - y, color);
        vga_pixel(cx - y, cy - x, color);
        vga_pixel(cx + y, cy - x, color);
        vga_pixel(cx + x, cy - y, color);
        y++;
        if (err < 0) {
            err += (2 * y) + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

// Written by: Philip and Mo
void vga_fill_circle(int32_t cx, int32_t cy, int32_t r, uint32_t color) {
    if (r < 0) {
        return;
    }
    int32_t x = r, y = 0, err = 1 - r;

    while (x >= y) {
        vga_hline(cx - x, cx + x, cy + y, color);
        vga_hline(cx - x, cx + x, cy - y, color);
        vga_hline(cx - y, cx + y, cy + x, color);
        vga_hline(cx - y, cx + y, cy - x, color);
        y++;
        if (err < 0) {
            err += (2 * y) + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

// Written by: Philip and Mo
static void ellipse_walk(
    int32_t cx,
    int32_t cy,
    int32_t rx,
    int32_t ry,
    uint32_t color,
    bool fill
) {
    if (rx < 0 || ry < 0) {
        return;
    }
    if (rx == 0) {
        vga_vline(cx, cy - ry, cy + ry, color);
        return;
    }
    if (ry == 0) {
        vga_hline(cx - rx, cx + rx, cy, color);
        return;
    }

    int32_t x0 = cx - rx, x1 = cx + rx;
    int32_t y0 = cy - ry, y1 = cy + ry;

    int64_t a = (int64_t)(x1 - x0);
    int64_t b = (int64_t)(y1 - y0);
    int64_t b1 = b & 1;
    int64_t dx = 4 * (1 - a) * b * b;
    int64_t dy = 4 * (b1 + 1) * a * a;
    int64_t err = dx + dy + b1 * a * a;

    y0 += (int32_t)((b + 1) / 2);
    y1 = y0 - (int32_t)b1;
    a *= 8 * a;
    b1 = 8 * b * b;

    do {
        if (fill) {
            vga_hline(x0, x1, y0, color);
            vga_hline(x0, x1, y1, color);
        } else {
            vga_pixel(x1, y0, color);
            vga_pixel(x0, y0, color);
            vga_pixel(x0, y1, color);
            vga_pixel(x1, y1, color);
        }
        int64_t e2 = 2 * err;
        if (e2 <= dy) {
            y0++;
            y1--;
            dy += a;
            err += dy;
        }
        if (e2 >= dx || 2 * err > dy) {
            x0++;
            x1--;
            dx += b1;
            err += dx;
        }
    } while (x0 <= x1);

    while (y0 - y1 < b) {
        if (fill) {
            vga_hline(x0 - 1, x1 + 1, y0, color);
            vga_hline(x0 - 1, x1 + 1, y1, color);
        } else {
            vga_pixel(x0 - 1, y0, color);
            vga_pixel(x1 + 1, y0, color);
            vga_pixel(x0 - 1, y1, color);
            vga_pixel(x1 + 1, y1, color);
        }
        y0++;
        y1--;
    }
}

// Written by: Philip and Mo
void vga_ellipse(
    int32_t cx,
    int32_t cy,
    int32_t rx,
    int32_t ry,
    uint32_t color
) {
    ellipse_walk(cx, cy, rx, ry, color, false);
}

// Written by: Philip and Mo
void vga_fill_ellipse(
    int32_t cx,
    int32_t cy,
    int32_t rx,
    int32_t ry,
    uint32_t color
) {
    ellipse_walk(cx, cy, rx, ry, color, true);
}
