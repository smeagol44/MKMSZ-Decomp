#ifndef MKMSZ_SCENE_MODEL_H
#define MKMSZ_SCENE_MODEL_H

#include "scene_geometry.h"

/* Actor models supply unindexed corners and four RGBA words per face.
 * This view ends at the depth layer. Tail size is unknown. */
typedef struct { u32 rgba[4]; } ModelColors;
typedef struct {
    int count;
    RawFace *faces;
    ModelColors *colors;
    byte padC[0xC];
    Transform transform;
    byte field38, layer;
} SceneModel;

void scene_emit_model_quads(SceneModel *, int, void *);

#endif
