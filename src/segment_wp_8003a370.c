#include "actors.h"
typedef struct {
    short x, y, z;
    byte pad6[2];
    short ox, oy, oz;
    byte padE[2];
    short vx, vy, vz;
    byte pad16[2];
    short ax, ay, az;
    byte pad1E[2];
    short t;
} Particle;
typedef struct {
    byte pad0[0x34];
    int period;
    byte pad38[8];
    int amp;
} Wave;
int angle_sine_q12(int a);
int angle_cosine_q12_alt(int a);
void func_8003A370(Particle *p, Wave *w)
{
    short t = p->t++;
    int ang = ((t << 16 >> 4) / w->period) * 2;
    p->vx += p->ax;
    p->vy += p->ay;
    p->vz += p->az;
    p->x += p->vx;
    p->y += p->vy;
    p->z += p->vz;
    p->ox = p->x + ((angle_cosine_q12_alt(ang) * w->amp) >> 12);
    p->oy = p->y;
    p->oz = p->z + ((angle_sine_q12(ang) * w->amp) >> 12);
}
