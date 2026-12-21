#ifndef MKMSZ_SCENE_GEOMETRY_H
#define MKMSZ_SCENE_GEOMETRY_H

#include "actors.h"
#include "matrix_ops.h"

/* The parser and the deduplicator see raw position triples. The fourth
 * halfword depends on corner number. The last pair packs S/T for the
 * final two corners. The deduplicator rewrites the triples in place. */
typedef struct { short x, y, z; } SceneVertex;
typedef struct { short x, y, z; u16 value; } RawCorner;
typedef struct { RawCorner corners[4]; u16 uv2, uv3; } RawFace;
SceneVertex *scene_index_face_vertices(RawFace *faces, int face_count, int *out_count);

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

typedef struct { short x, y, z, sx, sy; } Projected;

typedef char check_raw_face[sizeof(RawFace) == 36 ? 1 : -1];
typedef char check_indexed_face[sizeof(SceneFace) == sizeof(RawFace) ? 1 : -1];
typedef char check_scene_vertex[sizeof(SceneVertex) == 6 ? 1 : -1];
typedef char check_projected[sizeof(Projected) == 10 ? 1 : -1];

u32 scene_project_vertices(SceneVertex *, int);
void scene_emit_clipped_faces(SceneObject *, int, byte *, u32);
void scene_emit_alpha_faces(SceneObject *, int, byte *, u32);

#endif
