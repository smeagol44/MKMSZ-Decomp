#ifndef MKMSZ_STAGE_PATH_H
#define MKMSZ_STAGE_PATH_H

#include "actors.h"

typedef struct { short x, y, z, field6; } PathPoint;
typedef struct { short x, y, z; } PathTangent;

/* Last table in the geometry stream. The extents below measure space
 * between observed fields. Stock does not check a point limit here. */
typedef struct {
    int field0, count, x, y, z;
    PathPoint points[48];
    int scale[45];
    int active;
    u32 flags;
    int order;
    byte pad254[0x18];
    int minimum;
} Path;
typedef char check_path[sizeof(Path) == 0x270 ? 1 : -1];

/* Attachment numbers at Actor +DC start at one. The byte at +E1 is
 * the low byte of the integer part of the big-endian 16.16 parameter.
 * Apply the bias after unsigned address arithmetic in the offset helper. */
#define PATH_SEGMENT(a) (((byte *)(a))[0xE1])
#define PATH_SCALE_BIAS (sizeof(Path) - 0x194)

extern Path *stage_motion_path;
extern int path_try_attach_actor(Path *, Actor *, Controller *, int);
extern int path_refine_actor_parameter(Path *, Actor *, Controller *, int);
/* The frame loop retains the previous Y slot across inactive paths. */
extern int path_evaluate_motion(int id, int pos, int speed, u32 *out,
                         int *outX, volatile int *outY, int *outZ, Actor *actor, PathTangent *tangent);

#endif
