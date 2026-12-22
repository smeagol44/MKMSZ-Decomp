#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
Controller *player_find_nearest_opponent(void)
{
    Controller *found = 0;
    int best = 0x7FFFFFFF;
    int i;
    Controller *c;
    for (i = 0; i < 2; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c) {
            if (((c->actor->x - g_player_controller->actor->x) < 0
                     ? (g_player_controller->actor->x - c->actor->x)
                     : (c->actor->x - g_player_controller->actor->x)) < best) {
                best = c->actor->x - g_player_controller->actor->x;
                if (best < 0) best = g_player_controller->actor->x - c->actor->x;
                found = c;
            }
        }
    }
    return found;
}
