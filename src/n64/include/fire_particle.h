#ifndef FIRE_PARTICLE_H
#define FIRE_PARTICLE_H

#include "actors.h"

/* Fire passes each 0x80-byte record to 80039564. Setup writes the
 * palette at +0C and the effects process updates position at +4C. */
typedef struct {
    byte pad0[0xC];
    int palette;
    byte pad10[0xA];
    short field1A, field1C;
    byte pad1E[0x16];
    int field34, field38, field3C;
    byte pad40[0xC];
    int x, y, z;
    byte pad58[0x14];
    short field6C;
    byte pad6E[0x12];
} FireParticle;

extern FireParticle field_802F1148, field_802F11C8, field_802F1248;

#endif
