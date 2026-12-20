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

/* 80080D40 copies 20 bytes. The 0x0B mask set by 80064EC8 selects
 * offsets 4, 5 and 8..9 in both consumers. See docs/task12.md. */
typedef union { SoundParams params; byte message[20]; } StageSound;

extern void func_80064EC8(int, int, int, SoundParams *);
extern void wess_queue_tag_update(int, void *);
#endif
