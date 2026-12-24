#ifndef AZ_TOASTY_H
#define AZ_TOASTY_H
/* "Toasty!": after a heavy hit he sometimes leans into the picture. His
 * picture and voice come from the owner's Mortal Kombat Trilogy image. The
 * hits, the odds and the times are those of the reference. */
#include <byward/machine.h>

enum { TOASTY_WIDTH = 78, TOASTY_HEIGHT = 85, TOASTY_EVENT = 52, TOASTY_HOOK = 0x2e078 /* actor_install_reaction */ };
typedef struct {
    uint32_t random; /* its own, so that the game's stays as it is */
    uint8_t wait, step;
} Toasty;

/* Texels, red in the first byte. False if the image is damaged. */
bool toasty_picture(const uint8_t *donor, uint32_t pixels[TOASTY_WIDTH * TOASTY_HEIGHT]);
/* A reaction begins: the hook at TOASTY_HOOK. */
void toasty_struck(Toasty *t, const Machine *s);
void toasty_step(Toasty *t, Machine *s);
/* How far he is out of the picture, in the game's pixels, or -1. */
int toasty_away(const Toasty *t);
#endif
