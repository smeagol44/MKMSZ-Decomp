#ifndef MKMSZ_MOVING_RECORD_H
#define MKMSZ_MOVING_RECORD_H

#include "actors.h"

/* 800366B4 copies eight words and the three fields preceding them. */
typedef struct {
    byte pad0[0x10];
    u16 w;
    short h;
    int f14;
    int f18[8];
    byte pad38[0xB8 - 0x38];
} MovingRecord;

extern MovingRecord D_80111530[], *field_80111FF0;
extern int D_80291C04;
extern byte *field_80291C10;

#endif
