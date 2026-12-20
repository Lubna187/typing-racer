/* Unit tests for the SDL-free parts: asm fill routine, game logic, scores. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fb.h"
#include "game.h"
#include "score.h"
#include "words.h"

static int tests;
#define CHECK(c) do { tests++; if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); exit(1); } } while (0)

static void test_fill_span(void)
{
    /* every alignment (0..3 pixel offset) and many lengths, with guard pixels */
    for (size_t off = 0; off < 4; off++)
        for (size_t n = 0; n < 40; n++) {
            uint32_t *buf = aligned_alloc(64, 256 * 4);
            for (int i = 0; i < 256; i++) buf[i] = 0xDEADBEEF;
            fb_fill_span(buf + 8 + off, 0xFF123456u, n);
            for (size_t i = 0; i < 256; i++) {
                int inside = i >= 8 + off && i < 8 + off + n;
                CHECK(buf[i] == (inside ? 0xFF123456u : 0xDEADBEEFu));
            }
            free(buf);
        }
}

static void test_rect_clipping(void)
{
    Framebuffer fb;
    CHECK(fb_init(&fb, 64, 32));
    fb_clear(&fb, 0);
    fb_fill_rect(&fb, -10, -10, 20, 20, 0xFFFFFFFFu);  /* partly outside */
    fb_fill_rect(&fb, 60, 30, 100, 100, 0xFFFFFFFFu);
    CHECK(fb.px[0] == 0xFFFFFFFFu && fb.px[9 * 64 + 9] == 0xFFFFFFFFu && fb.px[10 * 64 + 10] == 0);
    CHECK(fb.px[31 * 64 + 63] == 0xFFFFFFFFu);
    fb_free(&fb);
}

static void test_game(void)
{
    remove("test_best.txt");
    Game g;
    game_init(&g, 42, "test_best.txt");
    CHECK(g.state == ST_MENU && !g.has_best);
    game_type_char(&g, 'a');
    CHECK(g.correct == 0 && g.wrong == 0); /* typing outside a race does nothing */

    game_start(&g);
    CHECK(g.state == ST_COUNTDOWN);
    for (int i = 0; i < 200 && g.state == ST_COUNTDOWN; i++) game_update(&g, 1 / 60.0f);
    CHECK(g.state == ST_RACE);

    /* a mistake counts and slows the car */
    char exp = game_expected_char(&g);
    game_type_char(&g, exp);
    float v = g.speed;
    CHECK(v > 0 && g.correct == 1);
    game_type_char(&g, exp == 'z' ? 'a' : 'z');
    CHECK(g.wrong == 1 && g.speed < v && g.cur_char == 1);
    game_type_char(&g, ' ');
    CHECK(g.wrong == 1); /* non letters ignored */

    /* perfect typist reaches the finish line */
    for (int step = 0; step < 60 * 120 && g.state == ST_RACE; step++) {
        if (step % 6 == 0) game_type_char(&g, game_expected_char(&g));
        game_update(&g, 1 / 60.0f);
    }
    CHECK(g.state == ST_FINISH);
    CHECK(g.result.wpm > 20 && g.result.accuracy > 90 && g.result.accuracy < 100.0f);
    CHECK(g.new_best);

    /* result was written and can be loaded again */
    Result r;
    CHECK(score_load("test_best.txt", &r) && r.wpm > 20);

    /* a worse run must not overwrite the best */
    Result worse = {99.0f, 1.0f, 100.0f};
    int has = 1;
    Result best = g.best;
    CHECK(!score_save_if_best("test_best.txt", &worse, &best, &has));
    CHECK(score_load("test_best.txt", &r) && r.wpm > g.best.wpm - 0.01f && r.wpm < g.best.wpm + 0.01f);
    remove("test_best.txt");
}

static void test_idle_player_does_not_move(void)
{
    Game g;
    game_init(&g, 7, "test_best2.txt");
    game_start(&g);
    for (int i = 0; i < 60 * 10; i++) game_update(&g, 1 / 60.0f);
    CHECK(g.state == ST_RACE && g.car_x == 0 && g.speed == 0);
}

static void test_words(void)
{
    unsigned a = 5, b = 5;
    for (int i = 0; i < 50; i++) CHECK(strcmp(words_pick(&a, NULL), words_pick(&b, NULL)) == 0);
    const char *prev = words_pick(&a, NULL);
    for (int i = 0; i < 200; i++) {
        const char *w = words_pick(&a, prev);
        CHECK(strcmp(w, prev) != 0 && strlen(w) >= 3 && strlen(w) < WORD_MAXLEN);
        prev = w;
    }
}

int main(void)
{
    test_fill_span();
    test_rect_clipping();
    test_game();
    test_idle_player_does_not_move();
    test_words();
    printf("all %d checks passed\n", tests);
    return 0;
}
