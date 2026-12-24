#ifndef BYWARD_ARTWORK_H
#define BYWARD_ARTWORK_H
#include <stdint.h>
#include <byward/asset.h>

/* SVG artwork, drawn from the unmodified file at the size that is needed. */
#ifdef __cplusplus
extern "C" {
#endif
/* Width divided by height of the artwork without its margins. */
float artwork_aspect(Asset svg);
/* Straight-alpha RGBA bytes, width * height, to be released with SDL_free.
 * margin keeps that many pixels clear on every side. */
uint32_t *artwork_pixels(Asset svg, int width, int height, int margin);

/* The engine's own mark. It belongs on an engine splash and nowhere else. */
extern const Asset byward_mark;
#ifdef __cplusplus
}
#endif
#endif
