#ifndef MKMSZ_SCENE_LAYERS_H
#define MKMSZ_SCENE_LAYERS_H

#include "actors.h"

/* File offsets lead to a 16-byte layer header, then 24-byte pieces. */
typedef struct {
    byte r, g, b, stop;
    u32 x, y;
    u16 dx, dy;
    int flags;
    short palette, texture;
} LayerPiece;

typedef struct {
    u32 x, y;
    int pad[2];
} SceneLayer;

typedef char check_layer_header[sizeof(SceneLayer) == 0x10 ? 1 : -1];
typedef char check_layer_piece[sizeof(LayerPiece) == 0x18 ? 1 : -1];

#endif
