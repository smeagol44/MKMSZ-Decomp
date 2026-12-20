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

extern Path *field_802C0FA8;
extern int func_80026D40(Path *, Actor *, Controller *, int);
extern int func_8002732C(Path *, Actor *, Controller *, int);
/* The frame loop retains the previous Y slot across inactive paths. */
extern int func_80027878(int id, int pos, int speed, u32 *out,
                         int *outX, volatile int *outY, int *outZ, Actor *actor, PathTangent *tangent);

#endif
