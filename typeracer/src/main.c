/* main.c - SDL2 front end: window, input, main loop, uploading the framebuffer.
 * SDL is used ONLY for window/events/presenting a finished pixel buffer. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fb.h"
#include "game.h"
#include "render.h"
#include "words.h"

typedef struct {
    unsigned seed;
    const char *best_path;
    int bot_wpm;          /* >0: autopilot types for you (demo / testing) */
    int fast;             /* run without real-time pacing */
    const char *shot;     /* prefix for BMP screenshots, implies quit after finish */
} Options;

static int save_bmp(const Framebuffer *fb, const char *path)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceFrom(fb->px, fb->w, fb->h, 32, fb->w * 4,
                                              0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    if (!s)
        return 0;
    int ok = SDL_SaveBMP(s, path) == 0;
    SDL_FreeSurface(s);
    return ok;
}

static void usage(const char *argv0)
{
    printf("Usage: %s [--seed N] [--best FILE] [--bot WPM] [--fast] [--shot PREFIX]\n"
           "  Enter = start/restart, Esc = quit, F12 = screenshot\n", argv0);
}

static int parse_args(int argc, char **argv, Options *o)
{
    o->seed = (unsigned)SDL_GetTicks() | 1u;
    o->best_path = "best.txt";
    o->bot_wpm = 0;
    o->fast = 0;
    o->shot = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--seed") && i + 1 < argc) o->seed = (unsigned)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--best") && i + 1 < argc) o->best_path = argv[++i];
        else if (!strcmp(argv[i], "--bot") && i + 1 < argc) o->bot_wpm = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--fast")) o->fast = 1;
        else if (!strcmp(argv[i], "--shot") && i + 1 < argc) o->shot = argv[++i];
        else { usage(argv[0]); return 0; }
    }
    return 1;
}

int main(int argc, char **argv)
{
    Options opt;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    if (!parse_args(argc, argv, &opt))
        return 1;

    SDL_Window *win = SDL_CreateWindow("Type Racer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       FB_WIDTH * 2, FB_HEIGHT * 2, SDL_WINDOW_RESIZABLE);
    SDL_Renderer *ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (win && !ren)
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) {
        fprintf(stderr, "window/renderer: %s\n", SDL_GetError());
        return 1;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); /* crisp pixels */
    SDL_RenderSetLogicalSize(ren, FB_WIDTH, FB_HEIGHT);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                         FB_WIDTH, FB_HEIGHT);

    Framebuffer fb;
    if (!tex || !fb_init(&fb, FB_WIDTH, FB_HEIGHT)) {
        fprintf(stderr, "init failed: %s\n", SDL_GetError());
        return 1;
    }

    Game game;
    game_init(&game, opt.seed, opt.best_path);
    unsigned bot_rng = opt.seed * 2654435761u + 1;
    float bot_acc = 0;
    int shot_race = 0, frame = 0, running = 1, shot_n = 0;
    Uint64 last = SDL_GetPerformanceCounter();
    SDL_StartTextInput();

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = 0;
            } else if (e.type == SDL_TEXTINPUT) {
                for (const char *p = e.text.text; *p; p++)
                    game_type_char(&game, *p);
            } else if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                switch (e.key.keysym.sym) {
                case SDLK_ESCAPE: running = 0; break;
                case SDLK_RETURN:
                case SDLK_KP_ENTER:
                    if (game.state == ST_MENU || game.state == ST_FINISH)
                        game_start(&game);
                    break;
                case SDLK_F12: {
                    char name[64];
                    snprintf(name, sizeof name, "screenshot_%02d.bmp", shot_n++);
                    if (save_bmp(&fb, name)) printf("saved %s\n", name);
                    break;
                }
                default: break;
                }
            }
        }

        /* time step */
        float dt;
        if (opt.fast) {
            dt = 1.0f / 60.0f;
        } else {
            Uint64 now = SDL_GetPerformanceCounter();
            dt = (float)((double)(now - last) / (double)SDL_GetPerformanceFrequency());
            last = now;
            if (dt > 0.05f) dt = 0.05f;
        }

        /* autopilot: starts the race and types with ~3% mistakes */
        if (opt.bot_wpm > 0) {
            if ((game.state == ST_MENU && frame > 10) || (game.state == ST_FINISH && !opt.shot && frame % 180 == 0))
                game_start(&game);
            if (game.state == ST_RACE) {
                float interval = 12.0f / (float)opt.bot_wpm; /* 5 chars per word */
                bot_acc += dt;
                while (bot_acc >= interval) {
                    bot_acc -= interval;
                    char c = game_expected_char(&game);
                    if (!c) break;
                    if (words_rand(&bot_rng) % 100 < 3)
                        c = (c == 'q') ? 'w' : 'q';
                    game_type_char(&game, c);
                }
            }
        }

        game_update(&game, dt);
        render_game(&fb, &game);

        /* scripted screenshots for documentation */
        if (opt.shot) {
            char name[256];
            if (frame == 5) { snprintf(name, sizeof name, "%s_menu.bmp", opt.shot); save_bmp(&fb, name); }
            if (game.state == ST_RACE && !shot_race && game.race_time > 7.0f) {
                shot_race = 1; snprintf(name, sizeof name, "%s_race.bmp", opt.shot); save_bmp(&fb, name);
            }
            if (game.state == ST_FINISH && game.speed < 40.0f) {
                snprintf(name, sizeof name, "%s_finish.bmp", opt.shot); save_bmp(&fb, name);
                printf("time %.2f s, %.1f WPM, %.1f%% accuracy, %d words missed\n",
                       game.result.time, game.result.wpm, game.result.accuracy, game.missed);
                running = 0;
            }
        }

        SDL_UpdateTexture(tex, NULL, fb.px, FB_WIDTH * (int)sizeof(uint32_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        if (!opt.fast)
            SDL_Delay(1);
        frame++;
    }

    fb_free(&fb);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
