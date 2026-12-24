#ifndef AZ_STARTER_H
#define AZ_STARTER_H
/* A character to begin with, made of nothing but this program's own drawings
 * and tones: a jointed figure in every state that the player can have, one
 * projectile and one leap. Whoever makes a character replaces its files one
 * after the other. */
#include <byward/soul.h>

/* Writes folder/id, which must not be there yet. */
bool starter_write(const char *folder, const char *id, const char *name, char error[SOUL_REASON]);
#endif
