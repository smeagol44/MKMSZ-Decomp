#ifndef MKMSZ_WIND_FACING_H
#define MKMSZ_WIND_FACING_H

/* The Wind helper reads the current controller and ignores incoming a0.
 * Use the period C declaration without a parameter list. Three stock
 * callers pass their actor, two leave the argument register alone. */
extern void wind_boss_face_player();

#endif
