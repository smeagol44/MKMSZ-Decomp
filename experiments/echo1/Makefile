# Echo I timing experiment. Needs a C11 compiler; echo_sdl also needs SDL3 (pkg-config sdl3).
CC      ?= cc
CFLAGS  ?= -O2 -g -std=c11 -Wall -Wextra -D_DEFAULT_SOURCE
SDL_CFLAGS := $(shell pkg-config --cflags sdl3 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl3 2>/dev/null)
COMMON  := src/echo_mixer.c src/echo_game.c src/echo_io.c

all: build/echo_model build/echo_sdl build/echo_miniaudio

build/echo_model: src/echo_model.c $(COMMON) src/*.h
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ src/echo_model.c $(COMMON) -lm

build/echo_sdl: src/echo_sdl.c $(COMMON) src/*.h
	@mkdir -p build
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ src/echo_sdl.c $(COMMON) $(SDL_LIBS) -lm

# miniaudio.h is NOT shipped in this package; fetch it (see README) into third_party/.
build/echo_miniaudio: src/echo_miniaudio.c
	@mkdir -p build
	$(CC) -O2 -g -std=c11 -D_DEFAULT_SOURCE -Ithird_party -o $@ src/echo_miniaudio.c -lm -lpthread -ldl

clean:
	rm -rf build
.PHONY: all clean
