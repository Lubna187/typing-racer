#include "words.h"

#include <string.h>

static const char *const LIST[] = {
    "road", "race", "speed", "drive", "wheel", "turn", "fast", "track", "engine", "brake",
    "gear", "lap", "start", "finish", "light", "green", "model", "sound", "river", "cloud",
    "stone", "bridge", "forest", "mount", "desert", "ocean", "island", "valley", "garden", "window",
    "table", "chair", "paper", "pencil", "screen", "keyboard", "mouse", "signal", "memory", "binary",
    "pixel", "buffer", "kernel", "stack", "queue", "array", "string", "number", "branch", "commit",
    "merge", "build", "debug", "logic", "cache", "thread", "socket", "driver", "system", "device",
    "energy", "motion", "rocket", "planet", "orbit", "galaxy", "silver", "golden", "purple", "orange",
    "yellow", "winter", "summer", "spring", "autumn", "friend", "family", "school", "teacher", "lesson",
    "puzzle", "answer", "reason", "simple", "strong", "quick", "smooth", "bright", "brave", "clever",
    "travel", "ticket", "market", "bottle", "candle", "mirror", "pocket", "button", "basket", "turbo",
};
#define LIST_N ((unsigned)(sizeof LIST / sizeof LIST[0]))

unsigned words_rand(unsigned *rng)
{
    unsigned x = *rng ? *rng : 2463534242u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *rng = x;
    return x;
}

const char *words_pick(unsigned *rng, const char *avoid)
{
    const char *w;
    do {
        w = LIST[words_rand(rng) % LIST_N];
    } while (avoid && strcmp(w, avoid) == 0);
    return w;
}
