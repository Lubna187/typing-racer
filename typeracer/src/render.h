#ifndef RENDER_H
#define RENDER_H
#include "fb.h"
#include "game.h"
/* Draws the complete frame (world, car, words, HUD, overlays) into `fb`. */
void render_game(Framebuffer *fb, const Game *g);
#endif
