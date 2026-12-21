#ifndef MKMSZ_MODEL_EFFECTS_H
#define MKMSZ_MODEL_EFFECTS_H

#include "scene_model.h"

/* Producer view of the stack allocation. The raw model consumer reads
 * the low byte of layer. The XY and XZ producers write a halfword.
 * The fragment grid leaves that halfword zero. */
typedef SceneExtra FaceColors;
typedef struct {
    int count;
    RawFace *faces;
    FaceColors *colors;
    byte padC[12];
    Transform transform;
    u16 layer;
    byte pad3A[14];
} EffectModel;
typedef char check_effect_model[sizeof(EffectModel) == 0x48 ? 1 : -1];

#endif
