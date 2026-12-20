#ifndef WORDS_H
#define WORDS_H
/* Picks a random word (3..8 lowercase letters). `rng` is a xorshift32 state so
 * results are reproducible for a given seed. `avoid` may be NULL. */
const char *words_pick(unsigned *rng, const char *avoid);
unsigned    words_rand(unsigned *rng);
#endif
