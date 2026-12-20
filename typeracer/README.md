# Type Racer

A 2D typing racing game written in C, SDL2 and x86-64 assembly (NASM).
Words are painted on the road. The faster and more accurately you type them, the faster
your car goes. At the finish line the game shows the race time and typing speed (WPM),
and the best result is saved to `best.txt`.

**Video demo:** https://www.youtube.com/watch?v=mr4GKE1TNh8

All graphics are drawn by hand into a custom software framebuffer (`src/fb.c`). SDL is
used only for the window, keyboard events and showing the finished pixel buffer.
The function `fb_fill_span` (used by every rectangle, gradient row and circle scanline)
is written in x86-64 assembly with SSE2 (`src/fill_span.asm`).

## Build and run

Linux (Ubuntu/Debian):

    sudo apt install build-essential nasm libsdl2-dev
    make
    make test
    ./typeracer

macOS (Apple Silicon), without the assembly routine:

    brew install sdl2
    make ASM=0
    ./typeracer

Tested on: Ubuntu x86-64 (with assembly) and macOS on Apple Silicon (`make ASM=0`).

## Controls

- Letters: type the highlighted word
- Enter: start / race again
- F12: save a screenshot
- Esc: quit

Options: `--seed N`, `--best FILE`, `--bot WPM` (autopilot types for you), `--fast`, `--shot PREFIX`.

## Rules

- A race has 30 words. Each correct key accelerates the car, friction slows it down,
  and a wrong key removes 25 % of the current speed.
- Words the car drives over before you finish them are counted as missed.
- WPM = (correct characters / 5) / minutes from GO to the last correct key.
- Accuracy = correct keys / all keys.
- The best result (highest WPM, accuracy as tie-break) is saved to `best.txt` as `time wpm accuracy`.

## Project layout

    src/fb.[ch]          framebuffer, rectangles, gradient, circles, bitmap font
    src/fill_span.asm    x86-64 SSE2 span fill (assembly routine)
    src/game.[ch]        game logic: states, speed model, typing, scoring
    src/render.[ch]      draws a whole frame
    src/words.[ch]       word list and random generator
    src/score.[ch]       best-result file
    src/main.c           SDL2 front end and main loop
    tests/test_core.c    unit tests (no SDL needed)
    docs/ARCHITECTURE.md design notes

See `docs/ARCHITECTURE.md` for details.
