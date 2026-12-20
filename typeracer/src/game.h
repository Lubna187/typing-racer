/* game.h - pure game logic (no SDL, no drawing) so it can be unit tested. */
#ifndef GAME_H
#define GAME_H

#include "score.h"

#define N_WORDS      30
#define WORD_MAXLEN  16
#define WORD_SCALE   3
#define WORD_CHAR_W  (6 * WORD_SCALE) /* pixels per character on the road */
#define WORD_SPACING 380.0f           /* world pixels between words */
#define FIRST_WORD_X 450.0f
#define CAR_LENGTH   120.0f

#define SPEED_BOOST  60.0f  /* px/s added per correct key */
#define SPEED_DECAY  0.8f   /* speed *= exp(-DECAY*dt) */
#define SPEED_MAX    1100.0f
#define MISTAKE_KEEP 0.75f  /* speed multiplier after a wrong key */
#define SPRINT_SPEED 250.0f /* after the last word the car coasts home */

typedef enum { ST_MENU, ST_COUNTDOWN, ST_RACE, ST_FINISH } GameState;

typedef struct {
    GameState state;

    char  words[N_WORDS][WORD_MAXLEN];
    float word_x[N_WORDS];
    int   cur_word, cur_char;
    float finish_x;

    float car_x, speed, wheel_angle;
    float race_time, countdown, flash, clock;
    float last_correct_time; /* race_time of the last correct key (for WPM) */
    int   correct, wrong, missed;

    Result result;     /* result of the last finished race */
    int    new_best;
    Result best;       /* best result from disk */
    int    has_best;
    char   best_path[256];

    unsigned rng;
} Game;

void game_init(Game *g, unsigned seed, const char *best_path);
void game_start(Game *g);                  /* menu/finish -> countdown */
void game_update(Game *g, float dt);
void game_type_char(Game *g, char c);      /* a typed character */
char game_expected_char(const Game *g);    /* 0 if none (used by the test bot) */
float game_live_wpm(const Game *g);
float game_progress(const Game *g);        /* 0..1 */

#endif
