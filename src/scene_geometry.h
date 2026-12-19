#ifndef MKMSZ_SCENE_GEOMETRY_H
#define MKMSZ_SCENE_GEOMETRY_H

#include "actors.h"
#include "matrix_ops.h"

/* After 8000353C the first three halfwords hold a vertex index and
 * texture coordinates. 80002588 links the color records separately. */
typedef struct { short index, s, t; u16 value; } SceneCorner;
typedef struct { SceneCorner corners[4]; u16 uv2, uv3; } SceneFace;
typedef byte SceneExtra[4][4];

/* Partial view of the 0x48-byte records installed by 80002588. */
typedef struct {
    int count;
    SceneFace *faces;
    SceneExtra *extra;
    byte padC[0xC];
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
