/* Build tool: draw the application mark into icon files.
 *   make_icon FILE.ico        all sizes that Windows asks for
 *   make_icon FILE.png SIZE   one square picture */
#include <SDL3/SDL.h>
#include <byward/artwork.h>
#include <stdio.h>
#include <string.h>

extern const Asset app_mark;

/* The mark fills small sizes and keeps a little air in large ones. */
static uint32_t *draw(int side)
{
    return artwork_pixels(app_mark, side, side, side / 64);
}

static bool png(const char *file, int side)
{
    uint32_t *pixels = draw(side);
    SDL_Surface *s = pixels ? SDL_CreateSurfaceFrom(side, side, SDL_PIXELFORMAT_RGBA32, pixels, side * 4) : NULL;
    bool ok = s && SDL_SavePNG(s, file);
    SDL_DestroySurface(s);
    SDL_free(pixels);
    return ok;
}

/* 32-bit bitmaps, bottom row first, each with an empty one-bit mask. */
static bool ico(const char *file)
{
    static const int sides[] = {16, 20, 24, 32, 40, 48, 64, 128, 256};
    enum { COUNT = SDL_arraysize(sides) };
    SDL_IOStream *out = SDL_IOFromFile(file, "wb");
    if (!out) return false;
    bool ok = SDL_WriteU16LE(out, 0) && SDL_WriteU16LE(out, 1) && SDL_WriteU16LE(out, COUNT);
    Uint32 at = 6 + 16 * COUNT;
    for (int i = 0; i < COUNT; ++i) {
        int n = sides[i];
        Uint32 mask = (Uint32)((n + 31) / 32 * 4 * n), size = 40 + (Uint32)(n * n * 4) + mask;
        ok = ok && SDL_WriteU8(out, (Uint8)n) && SDL_WriteU8(out, (Uint8)n) && SDL_WriteU16LE(out, 0) &&
             SDL_WriteU16LE(out, 1) && SDL_WriteU16LE(out, 32) && SDL_WriteU32LE(out, size) && SDL_WriteU32LE(out, at);
        at += size;
    }
    for (int i = 0; i < COUNT; ++i) {
        int n = sides[i];
        Uint32 mask = (Uint32)((n + 31) / 32 * 4 * n);
        uint32_t *pixels = draw(n);
        const Uint32 head[] = {40, (Uint32)n, (Uint32)n * 2, 1 | 32 << 16, 0, (Uint32)(n * n * 4) + mask, 0, 0, 0, 0};
        ok = ok && pixels;
        for (size_t j = 0; ok && j < SDL_arraysize(head); ++j) ok = SDL_WriteU32LE(out, head[j]);
        for (int y = n - 1; ok && y >= 0; --y) {
            for (int x = 0; ok && x < n; ++x) {
                Uint8 rgba[4];
                memcpy(rgba, pixels + y * n + x, 4);
                const Uint8 bgra[] = {rgba[2], rgba[1], rgba[0], rgba[3]};
                ok = SDL_WriteIO(out, bgra, 4) == 4;
            }
        }
        for (Uint32 j = 0; ok && j < mask; ++j) ok = SDL_WriteU8(out, 0);
        SDL_free(pixels);
    }
    return SDL_CloseIO(out) && ok;
}

int main(int argc, char **argv)
{
    int side = argc == 3 ? SDL_atoi(argv[2]) : 0;
    bool ok = argc == 2 ? ico(argv[1]) : side > 0 && side <= 2048 && png(argv[1], side);
    if (!ok) fprintf(stderr, "make_icon FILE.ico | FILE.png SIZE: %s\n", SDL_GetError());
    return ok ? 0 : 1;
}
