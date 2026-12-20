#ifndef SCORE_H
#define SCORE_H

typedef struct {
    float time;     /* seconds */
    float wpm;      /* words per minute (5 chars = 1 word) */
    float accuracy; /* 0..100 */
} Result;

/* Reads the best result from `path`. Returns 1 on success, 0 if no valid file. */
int score_load(const char *path, Result *out);

/* If `r` beats *best (or *has_best == 0) the file is rewritten and 1 is returned. */
int score_save_if_best(const char *path, const Result *r, Result *best, int *has_best);

#endif
