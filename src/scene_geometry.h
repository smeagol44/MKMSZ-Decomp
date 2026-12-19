#ifndef MKMSZ_SCENE_GEOMETRY_H
#define MKMSZ_SCENE_GEOMETRY_H

#include "actors.h"
#include "matrix_ops.h"

/* Partial view of the 0x48-byte records installed by 80002588. */
typedef struct {
    int count;
    void *faces;
    byte pad8[0x10];
    Transform t;
    u16 flags;
    byte pad3A[0xE];
} SceneObject;

typedef struct { short x, y, z; } SceneVertex;
typedef struct { short x, y, z, sx, sy; } Projected;

u32 func_8001A3B0(SceneVertex *, int);
void func_8001ACF4(SceneObject *, int, byte *, u32);
void func_8001B1CC(SceneObject *, int, byte *, u32);

#endif
