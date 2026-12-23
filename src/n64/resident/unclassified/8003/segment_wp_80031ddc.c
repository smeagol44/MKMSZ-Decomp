#include "actors.h"
extern Controller *player_find_nearest_opponent(void);
extern byte bridge_boss_active;
extern int prison_bridge_boss_active;
extern Actor *bridge_boss_actor;
extern Actor *encounter_actor;
int controller_opponent_side(Controller *c)
{
    Controller *o;
    if (c != g_player_controller) {
        if (c->actor->x < g_player_controller->actor->x) return 0x8000;
        return 0x4000;
    }
    o = player_find_nearest_opponent();
    if (!o) {
        if (bridge_boss_active) {
            if (bridge_boss_actor->x > g_player_controller->actor->x) return 0x8000;
            return 0x4000;
        }
        if (prison_bridge_boss_active) {
            if (encounter_actor->x > g_player_controller->actor->x) return 0x8000;
            return 0x4000;
        }
        return 0x5555;
    }
    if (o->actor->x > c->actor->x) return 0x8000;
    return 0x4000;
}
