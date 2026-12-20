/* fb.h - software framebuffer: all graphics of the game are drawn here
 * by hand (no SDL drawing calls, no game engine). */
#ifndef FB_H
#define FB_H

#include <stddef.h>
#include <stdint.h>

#define FB_WIDTH  640
#define FB_HEIGHT 360

#define RGB(r, g, b) (0xFF000000u | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

typedef struct {
    uint32_t *px; /* ARGB8888, row-major */
    int w, h;
} Framebuffer;

/* Implemented in x86-64 assembly (src/fill_span.asm), C fallback with -DNO_ASM.
 * Writes `n` copies of `color` starting at `dst`. */
void fb_fill_span(uint32_t *dst, uint32_t color, size_t n);

int  fb_init(Framebuffer *fb, int w, int h);
void fb_free(Framebuffer *fb);
void fb_clear(Framebuffer *fb, uint32_t color);
void fb_put(Framebuffer *fb, int x, int y, uint32_t color);
void fb_fill_rect(Framebuffer *fb, int x, int y, int w, int h, uint32_t color);
void fb_vgradient(Framebuffer *fb, int y0, int y1, uint32_t top, uint32_t bottom);
void fb_circle(Framebuffer *fb, int cx, int cy, int r, uint32_t color);
void fb_frame(Framebuffer *fb, int x, int y, int w, int h, uint32_t border, uint32_t fill);

/* Built-in 5x7 bitmap font (letters are case-insensitive). */
void fb_text(Framebuffer *fb, int x, int y, const char *s, int scale, uint32_t color);
int  fb_text_width(const char *s, int scale);
void fb_text_center(Framebuffer *fb, int cx, int y, const char *s, int scale, uint32_t color);

uint32_t color_lerp(uint32_t a, uint32_t b, float t);

#endif
