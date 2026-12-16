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

extern void func_8003A300(MotionView *v, BounceSpec *s);

void func_8005662C(MotionView *v, BounceSpec *s)
{
    func_8003A300(v, s);
    if ((short)v->position[1] >> 3 > s->y - s->floor) {
        v->velocity[1] = -((short)v->velocity[1] >> 1);
        v->position[1] = (s->y - s->floor) << 3;
    }
}
