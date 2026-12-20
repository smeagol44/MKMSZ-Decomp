#include "actors.h"

typedef struct {
    byte pad[8];
    u16 position[4], velocity[4], acceleration[4], ticks;
} MotionView;

typedef struct {
    byte pad[0x1E];
    short y;
    byte pad20[0x30];
    int floor;
} BounceSpec;

extern void motion_step_three_components(MotionView *v, BounceSpec *s);

void func_802ECF64(MotionView *v, BounceSpec *s)
{
    motion_step_three_components(v, s);
    if ((short)v->position[1] >> 3 > s->y - s->floor) {
        v->velocity[1] = -((short)v->velocity[1] >> 1);
        v->position[1] = (s->y - s->floor) << 3;
    }
}
