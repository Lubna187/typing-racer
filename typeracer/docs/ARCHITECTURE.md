# How the project works

## Structure

The code is split into a few files, each with one job:

- `main.c` opens the window with SDL2, reads the keyboard and shows the finished picture on screen. It is the only file that uses SDL.
- `game.c` holds the game rules: the speed of the car, typing, mistakes and the final result. It does not draw anything and does not use SDL, so it can be tested without a window.
- `render.c` draws one frame of the game (sky, road, car, words, top bar).
- `fb.c` is the framebuffer: a plain array of pixels in memory. It has functions to draw rectangles, circles, gradients and text. The text comes from a small 5x7 pixel font stored in the code.
- `words.c` picks random words, `score.c` reads and writes the best result.

Every frame the program does the same three things: update the game, draw it into the framebuffer, and send the framebuffer to the screen.

## The assembly function

Almost everything we draw is a filled area, so one function does most of the work: `fb_fill_span` in `src/fill_span.asm`. It writes the same color into a row of pixels.

It works in three steps:
1. It writes single pixels until the memory address is aligned to 16 bytes.
2. It writes 4 pixels at once using an SSE2 instruction (`movdqa`).
3. It writes the last 0 to 3 pixels one by one.

Rectangles, gradients, circles and text all call it row by row. The unit test checks it for every alignment and many lengths, and checks that it never writes outside the row. With `make ASM=0` a normal C version is used instead.

## How the speed works

- A correct key adds 60 to the speed.
- A wrong key multiplies the speed by 0.75 and the letter flashes red.
- Every frame the speed is reduced a little (friction), so the car slows down when you stop typing.

So typing fast and without mistakes gives the highest speed. At about 60 WPM the car goes around 375 pixels per second. Words are placed 380 pixels apart. If the car drives over a word before you finish it, that word is skipped and counted as missed. After the last word the car rolls to the finish line, so a race always ends.

## Result and best score

WPM is counted from the start signal until the last correct key: correct characters divided by 5, divided by the minutes. Accuracy is correct keys divided by all keys. The best result is stored in `best.txt` as one line: `time wpm accuracy`. A new result replaces it only if the WPM is higher (accuracy decides if the WPM is equal). The time is not used for ranking because every race has different random words.

## Tests

`make test` runs `tests/test_core.c`. It checks the assembly function, drawing near the screen edge, the typing rules, a full simulated race, saving and loading the best result, and that the random word list is repeatable for the same seed.

