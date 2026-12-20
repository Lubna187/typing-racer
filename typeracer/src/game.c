#include "game.h"

#include <ctype.h>
#include <math.h>
#include <string.h>

#include "words.h"

static void generate_track(Game *g)
{
    const char *prev = NULL;
    for (int i = 0; i < N_WORDS; i++) {
        const char *w = words_pick(&g->rng, prev);
        strncpy(g->words[i], w, WORD_MAXLEN - 1);
        g->words[i][WORD_MAXLEN - 1] = '\0';
        g->word_x[i] = FIRST_WORD_X + (float)i * WORD_SPACING;
        prev = g->words[i];
    }
    g->finish_x = g->word_x[N_WORDS - 1] + 500.0f;
}

static void reset_race(Game *g)
{
    g->cur_word = g->cur_char = 0;
    g->car_x = g->speed = g->wheel_angle = 0;
    g->race_time = g->flash = g->last_correct_time = 0;
    g->correct = g->wrong = g->missed = 0;
    g->new_best = 0;
    generate_track(g);
}

void game_init(Game *g, unsigned seed, const char *best_path)
{
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 1u;
    strncpy(g->best_path, best_path ? best_path : "best.txt", sizeof g->best_path - 1);
    g->has_best = score_load(g->best_path, &g->best);
    reset_race(g);
    g->state = ST_MENU;
}

void game_start(Game *g)
{
    if (g->state == ST_COUNTDOWN || g->state == ST_RACE)
        return;
    reset_race(g);
    g->countdown = 3.0f;
    g->state = ST_COUNTDOWN;
}

float game_live_wpm(const Game *g)
{
    if (g->race_time < 0.5f)
        return 0;
    return ((float)g->correct / 5.0f) / (g->race_time / 60.0f);
}

float game_progress(const Game *g)
{
    float p = (g->car_x + CAR_LENGTH) / g->finish_x;
    return p < 0 ? 0 : (p > 1 ? 1 : p);
}

char game_expected_char(const Game *g)
{
    if (g->state != ST_RACE || g->cur_word >= N_WORDS)
        return 0;
    return g->words[g->cur_word][g->cur_char];
}

static void finish_race(Game *g)
{
    float t = g->race_time > 0.01f ? g->race_time : 0.01f;
    int total = g->correct + g->wrong;
    g->result.time = t;
    /* WPM is measured from GO to the last correct key, so the final roll to the
     * line does not dilute the typing speed. Race time is reported separately. */
    float typing = g->last_correct_time > 1.0f ? g->last_correct_time : t;
    g->result.wpm = ((float)g->correct / 5.0f) / (typing / 60.0f);
    g->result.accuracy = total ? 100.0f * (float)g->correct / (float)total : 100.0f;
    g->new_best = score_save_if_best(g->best_path, &g->result, &g->best, &g->has_best);
    g->state = ST_FINISH;
}

static void advance_word(Game *g)
{
    g->cur_word++;
    g->cur_char = 0;
}

void game_type_char(Game *g, char c)
{
    if (g->state != ST_RACE || g->cur_word >= N_WORDS)
        return;
    c = (char)tolower((unsigned char)c);
    if (c < 'a' || c > 'z')
        return; /* ignore space, digits, ... */

    const char *w = g->words[g->cur_word];
    if (c == w[g->cur_char]) {
        g->correct++;
        g->last_correct_time = g->race_time;
        g->speed += SPEED_BOOST;
        if (g->speed > SPEED_MAX)
            g->speed = SPEED_MAX;
        if (w[++g->cur_char] == '\0')
            advance_word(g);
    } else {
        g->wrong++;
        g->speed *= MISTAKE_KEEP;
        g->flash = 0.25f;
    }
}

void game_update(Game *g, float dt)
{
    g->clock += dt;

    switch (g->state) {
    case ST_MENU:
        break;
    case ST_COUNTDOWN:
        g->countdown -= dt;
        if (g->countdown <= 0) {
            g->state = ST_RACE;
            g->race_time = 0;
        }
        break;
    case ST_RACE:
        g->race_time += dt;
        if (g->flash > 0)
            g->flash -= dt;

        /* words the car has already driven over are lost */
        while (g->cur_word < N_WORDS) {
            float w_end = g->word_x[g->cur_word] + (float)strlen(g->words[g->cur_word]) * WORD_CHAR_W;
            if (g->car_x <= w_end)
                break;
            g->missed++;
            advance_word(g);
        }

        g->speed *= expf(-SPEED_DECAY * dt);
        if (g->cur_word >= N_WORDS && g->speed < SPRINT_SPEED)
            g->speed = SPRINT_SPEED; /* nothing left to type: roll to the line */
        g->car_x += g->speed * dt;
        g->wheel_angle += g->speed * dt / 12.0f;

        if (g->car_x + CAR_LENGTH >= g->finish_x)
            finish_race(g);
        break;
    case ST_FINISH:
        g->speed *= expf(-1.5f * dt);
        g->car_x += g->speed * dt;
        g->wheel_angle += g->speed * dt / 12.0f;
        break;
    }
}
