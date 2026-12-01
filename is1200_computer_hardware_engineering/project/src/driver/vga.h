#ifndef VGA_H
#define VGA_H
#include "common.h"
#include <stdbool.h>
#include <stdint.h>

#ifndef VGA_BASE
    #define VGA_BASE 0x04000100u
#endif
#ifndef VGA_BUF_BASE
    #define VGA_BUF_BASE 0x08000000u
#endif
#ifndef VGA_BUF_LIMIT
    #define VGA_BUF_LIMIT 0x08025800u
#endif
#define VGA_BUF_SIZE (VGA_BUF_LIMIT - VGA_BUF_BASE)

/* used only if the Resolution register reads back nonsense */
#define VGA_DEFAULT_W 320
#define VGA_DEFAULT_H 240

/* build with -DVGA_FORCE_SINGLE_BUFFER=1 to never use a back buffer */
#ifndef VGA_FORCE_SINGLE_BUFFER
    #define VGA_FORCE_SINGLE_BUFFER 0
#endif

void vga_init(void);

/// Screen width in pixels
int32_t vga_width(void);
/// Screen height in pixels
int32_t vga_height(void);
/// Passes needed to paint a full screen into every buffer
int32_t vga_buffer_count(void);

/// Convert 8-bit RGB components into native pixel format
uint32_t vga_rgb(uint32_t r, uint32_t g, uint32_t b);

void vga_begin_frame(void);
void vga_show(void);

/* mark what a moving object covered; get back what an earlier frame left in
 * the buffer now being drawn. See docs/io_map.txt. */
void vga_mark_dirty(irect_s rect);
bool vga_stale_rect(irect_s *out_rect);

/* all primitives are clipped to the screen */
void vga_clear(uint32_t color);
void vga_pixel(int32_t x, int32_t y, uint32_t color);
void vga_hline(int32_t x0, int32_t x1, int32_t y, uint32_t color);
void vga_vline(int32_t x, int32_t y0, int32_t y1, uint32_t color);
void vga_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);
void vga_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
void vga_fill_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
void vga_circle(int32_t cx, int32_t cy, int32_t r, uint32_t color);
void vga_fill_circle(int32_t cx, int32_t cy, int32_t r, uint32_t color);
void vga_ellipse(
    int32_t cx,
    int32_t cy,
    int32_t rx,
    int32_t ry,
    uint32_t color
);
// vga_text.c: a 5x7 font, scale 1 gives 5x7 pixels, scale 2 gives 10x14
void vga_char(int32_t x, int32_t y, char c, int32_t scale, uint32_t color);
void vga_text(
    int32_t x,
    int32_t y,
    const char *s,
    int32_t scale,
    uint32_t color
);
void vga_text_dec(
    int32_t x,
    int32_t y,
    int32_t v,
    int32_t scale,
    uint32_t color
);
int32_t vga_text_width(const char *s, int32_t scale);

void vga_fill_ellipse(
    int32_t cx,
    int32_t cy,
    int32_t rx,
    int32_t ry,
    uint32_t color
);

#endif
