#ifndef STAGE_SOUND_H
#define STAGE_SOUND_H
#include "actors.h"

typedef struct {
    int kind;
    byte field4;
    byte field5;
    byte pad6[2];
    short field8;
} SoundParams;

/* 80064EC8 sets the prefix. 80080D40 reads 20 bytes, including
 * bytes not explicitly initialized by these stage routines. */
typedef union { SoundParams params; byte message[20]; } StageSound;

extern void func_80064EC8(int, int, int, SoundParams *);
extern void func_80080D40(int, void *);
#endif
