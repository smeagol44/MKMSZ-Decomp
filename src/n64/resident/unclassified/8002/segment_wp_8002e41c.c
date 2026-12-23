#include "actors.h"
extern Controller *controller_find_masked(u16 id, u16 mask);
extern int actor_faces_actor(Actor *a, Actor *b);
extern Controller *D_802ECE20;

int player_opponent_in_close_range_b(void)
{
    int i, d, p, q;
    Controller *c;
    Actor *a, *b;

    for (i = 0; i < 2; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c == 0)
            continue;
        if (c->action == 0x502)
            continue;
        if (c->health == 0)
            continue;
        a = D_802ECE20->actor;
        b = c->actor;
        p = a->y >> 8;
        d = p - (b->y >> 8);
        if (d < 0)
            d = (b->y >> 8) - p;
        if (d > 0x80)
            continue;
        p = a->x >> 8;
        d = p - (b->x >> 8);
        if (d < 0)
            d = (b->x >> 8) - p;
        if (d > 0x50)
            continue;
        if ((actor_faces_actor(a, b) & 0xFFFF) == 0x4000)
            continue;
        if (c->actor->y < c->floor_y)
            continue;
        return 0x8000;
    }
    return 0x4000;
}

