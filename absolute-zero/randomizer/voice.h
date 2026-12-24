#ifndef AZ_VOICE_H
#define AZ_VOICE_H
/* Single sounds of Mortal Kombat Trilogy that the game's own events play:
 * "Toasty!", and one line of Temple's opening, which the seed picks. Places
 * and pools are those of the reference (toasty.py, temple_intro_audio.py). */
#include "image.h"

enum { VOICES = 11 };
/* Which of them a seed picks, 0 to VOICES - 1: the first six replace what is
 * said at the start, the others Scorpion's laugh. */
int voice_of_seed(const char *seed);
void image_voice(Image *image, const uint8_t *clean, const uint8_t *donor, int voice);
void image_toasty(Image *image, const uint8_t *clean, const uint8_t *donor);
#endif
