#include "actors.h"
typedef struct { byte pad0[0x14]; int velocity_x; byte pad18[0x40]; int saved_velocity_x; } Mover;
void actor_slow_horizontal(Mover *m, int d)
{
    if (m->saved_velocity_x > 0) {
        m->saved_velocity_x -= d;
        if (m->saved_velocity_x < 0) m->saved_velocity_x = 0;
    } else {
        m->saved_velocity_x += d;
        if (m->saved_velocity_x > 0) m->saved_velocity_x = 0;
    }
    m->velocity_x = m->saved_velocity_x;
}
