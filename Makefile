# Type Racer - build with `make`, run with `./typeracer`
# make ASM=0   -> use the C fallback instead of the NASM routine
CC      ?= cc
NASM    ?= nasm
CFLAGS  ?= -O2 -g
CFLAGS  += -std=c11 -Wall -Wextra -Wpedantic -MMD -MP
SDL_CFLAGS := $(shell sdl2-config --cflags)
SDL_LIBS   := $(shell sdl2-config --libs)
LDLIBS  := -lm

UNAME_S := $(shell uname -s)

ASM ?= 1
ifeq ($(ASM),1)
  ASM_OBJ := build/fill_span.o
  ifeq ($(UNAME_S),Darwin)
    # macOS: Mach-O object, underscore-prefixed symbols, x86-64 code
    # (runs natively on Intel Macs, through Rosetta 2 on Apple Silicon)
    NASM_FLAGS := -f macho64 --prefix _
    CFLAGS  += -arch x86_64
    LDFLAGS += -arch x86_64
  else
    NASM_FLAGS := -f elf64 -g -F dwarf
  endif
else
  CFLAGS += -DNO_ASM
  ASM_OBJ :=
endif

CORE_OBJ := build/fb.o build/words.o build/score.o build/game.o build/render.o $(ASM_OBJ)

all: typeracer

typeracer: $(CORE_OBJ) build/main.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(SDL_LIBS) $(LDLIBS)

build/test_core: $(CORE_OBJ) build/test_core.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

test: build/test_core
	./build/test_core

build/main.o: src/main.c | build
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c -o $@ $<

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c -o $@ $<

build/test_core.o: tests/test_core.c | build
	$(CC) $(CFLAGS) -Isrc -c -o $@ $<

build/%.o: src/%.asm | build
	$(NASM) $(NASM_FLAGS) -o $@ $<

build:
	mkdir -p build

clean:
	rm -rf build typeracer

.PHONY: all test clean

-include build/*.d
