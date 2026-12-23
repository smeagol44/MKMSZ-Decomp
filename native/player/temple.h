#ifndef AURORA_TEMPLE_H
#define AURORA_TEMPLE_H
#include "engine.h"

/* A render list, never a target pointer graph. The host presents only
 * the most recent camera sample. */
enum { ATLAS_SIDE = 1024, QUAD_LIMIT = 2602 };
typedef struct {
    int16_t x, y;
    uint16_t u, v;
    uint32_t tint;
} TemplePoint;
typedef struct {
    TemplePoint p[4];
    int depth, order;
} TempleQuad;
typedef struct {
    const uint32_t *atlas;
    const TempleQuad *quads;
    unsigned count;
    int camera_x;
} TempleView;

enum { SCENE_OBJECTS = 331 };
typedef struct { int16_t matrix[9]; int x,y,z; bool visible; } ScenePose;
const TempleView *temple_camera(struct Temple *scene, int x, int y, int z, const ScenePose *pose);
const TempleView *temple_view(struct Temple *scene, int player_x);
void temple_unpack(const uint8_t *rom, uint32_t start, uint32_t length, uint8_t *target);
void temple_report(Visit visitor, void *context);
#endif
