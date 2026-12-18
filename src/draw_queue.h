#ifndef MKMSZ_DRAW_QUEUE_H
#define MKMSZ_DRAW_QUEUE_H

#include "actors.h"

typedef struct { u32 w0, w1; } Gfx;
typedef struct { Gfx *dl; int f4, f8, active, f10; } DrawBuffer;
extern DrawBuffer field_802C1B38[];
extern Gfx *D_802C18F0;

typedef struct {
    short x, y, z, pad, s, t;
    byte r, g, b, a;
} DrawVertex;

typedef struct DrawNode {
    struct DrawNode *next;
    byte *tiles;
    DrawVertex vertices[4];
    u16 kind, texture, palette, combine;
    int mode;
    int field54;
} DrawNode;

typedef char check_draw_node[sizeof(DrawNode) == 0x58 ? 1 : -1];
extern DrawNode field_802D0E40[];
extern void (*field_8009F708[])(DrawNode *);

#endif
