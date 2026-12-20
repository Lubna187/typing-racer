#include "score.h"

#include <stdio.h>

int score_load(const char *path, Result *out)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return 0;
    int ok = fscanf(f, "%f %f %f", &out->time, &out->wpm, &out->accuracy) == 3;
    fclose(f);
    return ok && out->wpm >= 0 && out->time > 0;
}

/* Higher WPM is better; equal WPM is decided by accuracy. (Time is not used for
 * ranking because every race gets a different random word list.) */
static int is_better(const Result *a, const Result *b)
{
    if (a->wpm != b->wpm)
        return a->wpm > b->wpm;
    return a->accuracy > b->accuracy;
}

int score_save_if_best(const char *path, const Result *r, Result *best, int *has_best)
{
    if (*has_best && !is_better(r, best))
        return 0;
    FILE *f = fopen(path, "w");
    if (!f)
        return 0;
    fprintf(f, "%.2f %.2f %.2f\n", r->time, r->wpm, r->accuracy);
    fclose(f);
    *best = *r;
    *has_best = 1;
    return 1;
}
