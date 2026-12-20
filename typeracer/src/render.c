#include "render.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define HORIZON  175
#define ROAD_TOP 205
#define ROAD_BOT 325
#define CAR_SX   100 /* screen x of the car */
#define CAR_Y    246

static const uint32_t C_WHITE = RGB(240, 240, 245);
static const uint32_t C_GREEN = RGB(90, 230, 120);
static const uint32_t C_RED   = RGB(255, 80, 80);
static const uint32_t C_GOLD  = RGB(255, 205, 60);
static const uint32_t C_DIM   = RGB(150, 155, 170);

static int floordiv(int a, int b)
{
    int q = a / b;
    return (a % b != 0 && (a < 0)) ? q - 1 : q;
}

static unsigned hash32(unsigned x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}

static void draw_hills(Framebuffer *fb, float cam, float parallax, float base, float amp, uint32_t color)
{
    for (int x = 0; x < FB_WIDTH; x++) {
        float u = ((float)x + cam * parallax) * 0.011f;
        int h = (int)(base + amp * sinf(u) + amp * 0.5f * sinf(u * 2.7f + 1.3f));
        fb_fill_rect(fb, x, HORIZON - h, 1, h, color);
    }
}

static void draw_world(Framebuffer *fb, const Game *g)
{
    const float cam = g->car_x - CAR_SX;
    const int cami = (int)floorf(cam);

    /* sky + parallax hills */
    fb_vgradient(fb, 0, HORIZON, RGB(70, 140, 235), RGB(190, 225, 250));
    fb_circle(fb, 520, 60, 22, RGB(255, 240, 170));
    draw_hills(fb, cam, 0.10f, 38, 16, RGB(110, 150, 190));
    draw_hills(fb, cam, 0.25f, 22, 12, RGB(70, 125, 110));

    /* grass with scrolling stripes */
    fb_fill_rect(fb, 0, HORIZON, FB_WIDTH, FB_HEIGHT - HORIZON, RGB(62, 142, 72));
    for (int i = floordiv(cami, 70); i <= floordiv(cami + FB_WIDTH, 70); i += 2) {
        int sx = i * 70 - cami;
        fb_fill_rect(fb, sx, HORIZON, 70, ROAD_TOP - HORIZON, RGB(54, 128, 64));
        fb_fill_rect(fb, sx, ROAD_BOT, 70, FB_HEIGHT - ROAD_BOT, RGB(54, 128, 64));
    }

    /* roadside poles */
    for (int i = floordiv(cami, 160); i <= floordiv(cami + FB_WIDTH, 160); i++) {
        int sx = i * 160 - cami;
        fb_fill_rect(fb, sx, 176, 3, 29, RGB(90, 70, 50));
        fb_fill_rect(fb, sx - 5, 170, 13, 8, RGB(40, 110, 50));
    }

    /* asphalt */
    fb_vgradient(fb, ROAD_TOP, ROAD_BOT, RGB(72, 74, 84), RGB(54, 56, 64));

    /* kerbs */
    for (int i = floordiv(cami, 24); i <= floordiv(cami + FB_WIDTH, 24); i++) {
        int sx = i * 24 - cami;
        uint32_t c = (i & 1) ? RGB(220, 40, 40) : RGB(245, 245, 245);
        fb_fill_rect(fb, sx, ROAD_TOP, 24, 8, c);
        fb_fill_rect(fb, sx, ROAD_BOT - 8, 24, 8, c);
    }

    /* lane dashes */
    for (int i = floordiv(cami, 80); i <= floordiv(cami + FB_WIDTH, 80); i++) {
        int sx = i * 80 - cami;
        fb_fill_rect(fb, sx, 224, 40, 3, RGB(210, 210, 215));
        fb_fill_rect(fb, sx, 303, 40, 3, RGB(210, 210, 215));
    }

    /* speed streaks (world fixed, so they flow past the car) */
    if (g->speed > 200) {
        for (int i = floordiv(cami - 200, 70); i <= floordiv(cami + FB_WIDTH, 70); i++) {
            unsigned h = hash32((unsigned)i);
            if ((float)(h % 4) < g->speed / 250.0f) {
                int len = 15 + (int)(g->speed / 25.0f);
                fb_fill_rect(fb, i * 70 - cami, ROAD_TOP + 12 + (int)((h >> 8) % 96), len, 2, RGB(120, 122, 134));
            }
        }
    }

    /* finish line */
    int fsx = (int)(g->finish_x - cam);
    if (fsx < FB_WIDTH && fsx + 40 > 0) {
        for (int r = 0; r < (ROAD_BOT - ROAD_TOP) / 8; r++)
            for (int c = 0; c < 4; c++)
                fb_fill_rect(fb, fsx + c * 8, ROAD_TOP + r * 8, 8, 8,
                             ((r + c) & 1) ? RGB(20, 20, 20) : RGB(250, 250, 250));
        fb_fill_rect(fb, fsx - 4, 150, 5, 56, RGB(200, 200, 205));
        fb_fill_rect(fb, fsx + 31, 150, 5, 56, RGB(200, 200, 205));
        fb_fill_rect(fb, fsx - 4, 142, 40, 14, RGB(30, 30, 40));
        fb_text_center(fb, fsx + 16, 145, "FINISH", 1, C_WHITE);
    }
}

static void draw_words(Framebuffer *fb, const Game *g)
{
    const float cam = g->car_x - CAR_SX;
    const int ty = 258;
    for (int i = g->cur_word; i < N_WORDS; i++) {
        int sx = (int)(g->word_x[i] - cam);
        int len = (int)strlen(g->words[i]);
        if (sx > FB_WIDTH)
            break;
        if (sx + len * WORD_CHAR_W < 0)
            continue;

        if (i == g->cur_word && g->state == ST_RACE) {
            /* highlight plate under the active word */
            fb_fill_rect(fb, sx - 6, ty - 6, len * WORD_CHAR_W + 10, 7 * WORD_SCALE + 12, RGB(30, 34, 50));
            for (int k = 0; k < len; k++) {
                char s[2] = {g->words[i][k], 0};
                uint32_t col = (k < g->cur_char) ? C_GREEN : C_WHITE;
                if (k == g->cur_char && g->flash > 0)
                    col = C_RED;
                fb_text(fb, sx + k * WORD_CHAR_W, ty, s, WORD_SCALE, col);
            }
            /* caret under the next character */
            fb_fill_rect(fb, sx + g->cur_char * WORD_CHAR_W, ty + 7 * WORD_SCALE + 2, 5 * WORD_SCALE, 2,
                         g->flash > 0 ? C_RED : RGB(80, 200, 255));
        } else {
            fb_text(fb, sx, ty, g->words[i], WORD_SCALE, RGB(205, 205, 215));
        }
    }
}

static void draw_car(Framebuffer *fb, int x, int y, float wheel, float speed)
{
    const uint32_t body = RGB(210, 40, 45), dark = RGB(140, 25, 32), glass = RGB(150, 210, 240);
    y += (int)(sinf(wheel * 1.7f) * (speed / 500.0f)); /* engine vibration */

    fb_fill_rect(fb, x + 6, y + 47, 110, 5, RGB(38, 40, 46));            /* shadow */
    fb_fill_rect(fb, x, y + 18, 120, 20, body);                           /* lower body */
    fb_fill_rect(fb, x, y + 33, 120, 5, dark);
    fb_fill_rect(fb, x, y + 26, 120, 3, RGB(250, 250, 250));              /* stripe */
    for (int i = 0; i < 16; i++)                                          /* cabin trapezoid */
        fb_fill_rect(fb, x + 46 - i, y + 2 + i, 32 + 2 * i, 1, body);
    for (int i = 2; i < 15; i++)                                          /* windows */
        fb_fill_rect(fb, x + 51 - i, y + 2 + i, 22 + 2 * i, 1, glass);
    fb_fill_rect(fb, x + 60, y + 4, 4, 14, body);                         /* pillar */
    fb_fill_rect(fb, x - 2, y + 9, 16, 3, dark);                          /* spoiler */
    fb_fill_rect(fb, x + 3, y + 12, 3, 8, dark);
    fb_fill_rect(fb, x + 114, y + 21, 6, 5, RGB(255, 235, 120));          /* headlight */
    fb_fill_rect(fb, x, y + 21, 4, 5, RGB(255, 120, 40));                 /* tail light */

    const int wx[2] = {x + 28, x + 94};
    for (int k = 0; k < 2; k++) {
        int cy = y + 38;
        fb_circle(fb, wx[k], cy, 12, RGB(22, 22, 26));
        fb_circle(fb, wx[k], cy, 7, RGB(185, 188, 198));
        for (int s = 0; s < 3; s++) {
            float a = wheel + (float)s * 2.0944f;
            for (int r = 0; r <= 6; r++)
                fb_put(fb, wx[k] + (int)(cosf(a) * (float)r), cy + (int)(sinf(a) * (float)r), RGB(70, 72, 82));
        }
        fb_circle(fb, wx[k], cy, 2, RGB(40, 40, 46));
    }
}

static void draw_hud(Framebuffer *fb, const Game *g)
{
    char buf[64];
    fb_fill_rect(fb, 0, 0, FB_WIDTH, 34, RGB(18, 22, 38));
    fb_fill_rect(fb, 0, 34, FB_WIDTH, 2, RGB(70, 80, 120));

    snprintf(buf, sizeof buf, "TIME %.1f", g->race_time);
    fb_text(fb, 10, 10, buf, 2, C_WHITE);
    snprintf(buf, sizeof buf, "WPM %d", (int)(game_live_wpm(g) + 0.5f));
    fb_text(fb, 150, 10, buf, 2, C_GOLD);
    int total = g->correct + g->wrong;
    snprintf(buf, sizeof buf, "ACC %d%%", total ? (int)(100.0f * (float)g->correct / (float)total + 0.5f) : 100);
    fb_text(fb, 270, 10, buf, 2, g->wrong ? C_WHITE : C_GREEN);
    snprintf(buf, sizeof buf, "SPEED %d", (int)(g->speed / 3.0f));
    fb_text(fb, 450, 10, buf, 2, RGB(120, 200, 255));

    /* speed bar */
    fb_fill_rect(fb, 450, 28, 160, 4, RGB(50, 55, 80));
    fb_fill_rect(fb, 450, 28, (int)(160.0f * g->speed / SPEED_MAX), 4, color_lerp(C_GREEN, C_RED, g->speed / SPEED_MAX));

    /* progress bar */
    fb_frame(fb, 20, 338, 600, 14, RGB(230, 230, 240), RGB(30, 34, 50));
    fb_fill_rect(fb, 22, 340, (int)(596.0f * game_progress(g)), 10, RGB(80, 200, 255));
    fb_fill_rect(fb, 22 + (int)(590.0f * game_progress(g)), 338, 6, 14, C_GOLD);
}

static void panel(Framebuffer *fb, int x, int y, int w, int h)
{
    fb_frame(fb, x, y, w, h, RGB(200, 205, 230), RGB(16, 20, 36));
}

static void draw_overlays(Framebuffer *fb, const Game *g)
{
    char buf[64];
    const int cx = FB_WIDTH / 2;

    if (g->state == ST_MENU) {
        panel(fb, 100, 70, 440, 220);
        fb_text_center(fb, cx, 92, "TYPE RACER", 6, C_GOLD);
        fb_text_center(fb, cx, 150, "TYPE THE WORDS ON THE ROAD", 2, C_WHITE);
        fb_text_center(fb, cx, 172, "FASTER AND CLEANER - FASTER CAR", 2, C_DIM);
        if (((int)(g->clock * 2)) & 1)
            fb_text_center(fb, cx, 214, "PRESS ENTER TO START", 2, C_GREEN);
        if (g->has_best) {
            snprintf(buf, sizeof buf, "BEST %.1f WPM  %.0f%%", g->best.wpm, g->best.accuracy);
            fb_text_center(fb, cx, 250, buf, 2, RGB(120, 200, 255));
        }
    } else if (g->state == ST_COUNTDOWN) {
        snprintf(buf, sizeof buf, "%d", (int)ceilf(g->countdown));
        fb_text_center(fb, cx, 70, buf, 14, C_GOLD);
    } else if (g->state == ST_RACE && g->race_time < 0.7f) {
        fb_text_center(fb, cx, 70, "GO!", 14, C_GREEN);
    } else if (g->state == ST_FINISH) {
        panel(fb, 120, 56, 400, 240);
        fb_text_center(fb, cx, 70, "FINISH!", 5, C_GOLD);
        snprintf(buf, sizeof buf, "TIME  %.2f S", g->result.time);
        fb_text_center(fb, cx, 124, buf, 3, C_WHITE);
        snprintf(buf, sizeof buf, "SPEED %.1f WPM", g->result.wpm);
        fb_text_center(fb, cx, 154, buf, 3, C_WHITE);
        snprintf(buf, sizeof buf, "ACCURACY %.1f%%", g->result.accuracy);
        fb_text_center(fb, cx, 184, buf, 3, C_WHITE);
        if (g->new_best) {
            fb_text_center(fb, cx, 222, "NEW BEST!", 3, C_GREEN);
        } else if (g->has_best) {
            snprintf(buf, sizeof buf, "BEST %.1f WPM", g->best.wpm);
            fb_text_center(fb, cx, 222, buf, 2, RGB(120, 200, 255));
        }
        fb_text_center(fb, cx, 262, "ENTER AGAIN   ESC QUIT", 2, C_DIM);
    }
}

void render_game(Framebuffer *fb, const Game *g)
{
    draw_world(fb, g);
    draw_words(fb, g);
    draw_car(fb, CAR_SX, CAR_Y, g->wheel_angle, g->speed);
    draw_hud(fb, g);
    draw_overlays(fb, g);
}
