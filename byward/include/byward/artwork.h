#ifndef ABSOLUTE_ZERO_ART_H
#define ABSOLUTE_ZERO_ART_H
#include <stddef.h>
#include <stdint.h>

/* The two official marks, drawn from the unmodified SVG files at the size
 * that is needed. ART_ENGINE belongs to the engine splash and nowhere else. */
typedef enum { ART_APP, ART_ENGINE, ART_COUNT } Art;

#ifdef __cplusplus
extern "C" {
#endif
/* Width divided by height of the artwork without its margins. */
float art_aspect(Art which);
/* Straight-alpha RGBA bytes, width * height, to be released with SDL_free.
 * margin keeps that many pixels clear on every side. */
uint32_t *art_pixels(Art which, int width, int height, int margin);

extern const unsigned char app_mark[], engine_mark[], font_medium[], font_regular[];
extern const size_t app_mark_size, engine_mark_size, font_medium_size, font_regular_size;
#ifdef __cplusplus
}
#endif
#endif
