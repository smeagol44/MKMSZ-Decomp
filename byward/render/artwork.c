#include "art.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpragmas"
#pragma GCC diagnostic ignored "-Wunknown-warning-option"
#pragma GCC diagnostic ignored "-Weverything"
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include <nanosvg.h>
#include <nanosvgrast.h>
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

typedef struct {
    NSVGimage *image;
    float x, y, w, h;
} Drawing;

/* The parser changes its input, so it gets a copy. */
static Drawing parse(Art which)
{
    const unsigned char *source = which == ART_APP ? app_mark : engine_mark;
    size_t size = which == ART_APP ? app_mark_size : engine_mark_size;
    Drawing d = {0};
    char *text = SDL_malloc(size + 1);
    if (!text) return d;
    memcpy(text, source, size);
    text[size] = 0;
    d.image = nsvgParse(text, "px", 96);
    SDL_free(text);
    if (!d.image || !d.image->shapes) return d;
    float box[4] = {1e9f, 1e9f, -1e9f, -1e9f};
    for (NSVGshape *s = d.image->shapes; s; s = s->next) {
        box[0] = SDL_min(box[0], s->bounds[0]);
        box[1] = SDL_min(box[1], s->bounds[1]);
        box[2] = SDL_max(box[2], s->bounds[2]);
        box[3] = SDL_max(box[3], s->bounds[3]);
    }
    d.x = box[0];
    d.y = box[1];
    d.w = box[2] - box[0];
    d.h = box[3] - box[1];
    return d;
}

float art_aspect(Art which)
{
    static float known[ART_COUNT];
    if (known[which] <= 0) {
        Drawing d = parse(which);
        known[which] = d.w > 0 && d.h > 0 ? d.w / d.h : 1;
        nsvgDelete(d.image);
    }
    return known[which];
}

uint32_t *art_pixels(Art which, int width, int height, int margin)
{
    Drawing d = parse(which);
    NSVGrasterizer *r = nsvgCreateRasterizer();
    uint32_t *pixels = width > 0 && height > 0 ? SDL_calloc((size_t)width * (size_t)height, 4) : NULL;
    if (r && pixels && d.w > 0 && d.h > 0) {
        float w = (float)(width - 2 * margin), h = (float)(height - 2 * margin);
        float scale = SDL_min(w / d.w, h / d.h);
        nsvgRasterize(r, d.image, ((float)width - d.w * scale) / 2 - d.x * scale,
                      ((float)height - d.h * scale) / 2 - d.y * scale, scale, (unsigned char *)pixels, width, height,
                      width * 4);
    } else {
        SDL_free(pixels);
        pixels = NULL;
    }
    nsvgDeleteRasterizer(r);
    nsvgDelete(d.image);
    return pixels;
}
