#include "actors.h"
extern int controller_opponent_side(Controller *);
extern void actor_wall_distances(Actor *, int *, int *);

int fighter_wall_ahead(Controller *c, int limit, int unused)
{
    int value1;
    int value2;

    actor_wall_distances(g_current_controller->actor, &value1, &value2);
    if (controller_opponent_side(c) == 0x8000) {
        value1 = value2;
    }
    g_current_controller->arg0 = 0x40000;
    if (value1 < limit) {
        return 0x8000;
    }
    return 0x4000;
}
