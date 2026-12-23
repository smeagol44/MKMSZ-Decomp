#ifndef MKMSZ_DRAW_QUEUE_H
#define MKMSZ_DRAW_QUEUE_H

#include "actors.h"

typedef struct { u32 w0, w1; } Gfx;
typedef struct {
    Gfx *dl;
    int f4;
    int command_bytes;
    int available;
    int f10;
} DrawBuffer;
typedef char check_draw_buffer[sizeof(void *) != 4 || sizeof(DrawBuffer) == 0x14 ? 1 : -1];
extern DrawBuffer display_lists[];
extern Gfx *D_802C18F0;

typedef struct {
    short x, y, z, pad, s, t;
    byte r, g, b, a;
} DrawVertex;

/* Raw model quads copy X/Y and RGBA as aligned big-endian words.
 * The producers share all four slots with the field-wise view. */
typedef struct {
    u32 xy;
    short z, pad, s, t;
    u32 rgba;
} DrawPackedVertex;
typedef union {
    DrawVertex fields[4];
    DrawPackedVertex packed[4];
} DrawQuad;
typedef char check_draw_vertex[
    sizeof(DrawVertex) == 16 && sizeof(DrawPackedVertex) == 16 ? 1 : -1];

/* The cursor points at writable storage even when submission is full.
 * Producers can populate the last slot but never link it into a bucket. */
enum {
    DRAW_NODES_PER_SLOT = 1000,
    DRAW_SUBMIT_LIMIT = DRAW_NODES_PER_SLOT - 1,
    DRAW_BUCKET_MASK = 0x3FF,
    DRAW_RGB_UNITY = 128
};

/* Indices into the dispatch table at 8009F708. */
enum {
    DRAW_TEXTURED_QUAD = 0,
    DRAW_UNTEXTURED_QUAD = 1,
    DRAW_TEXTURED_RECT = 2
};

typedef struct DrawNode {
    struct DrawNode *next;
    byte *tiles;
    DrawQuad vertices;
    u16 kind, texture, palette, combine;
    int mode;
    int field54;
} DrawNode;

typedef char check_draw_node[sizeof(DrawNode) == 0x58 ? 1 : -1];
extern DrawNode draw_buckets[];
extern DrawNode *draw_node_cursor;
extern int draw_node_count;

void draw_scale_node_rgb(DrawNode *node);
extern void (*field_8009F708[])(DrawNode *);

#endif
