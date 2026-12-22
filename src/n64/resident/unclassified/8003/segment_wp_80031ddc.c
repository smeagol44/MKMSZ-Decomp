#include "actors.h"
extern Controller *player_find_nearest_opponent(void);
extern byte field_802C0C80;
extern int field_8009A8DC;
extern Actor *field_802C19C8;
extern Actor *field_802C1900;
int controller_opponent_side(Controller *c)
{
    Controller *o;
    if (c != g_player_controller) {
        if (c->actor->x < g_player_controller->actor->x) return 0x8000;
        return 0x4000;
    }
    o = player_find_nearest_opponent();
    if (!o) {
        if (field_802C0C80) {
            if (field_802C19C8->x > g_player_controller->actor->x) return 0x8000;
            return 0x4000;
        }
        if (field_8009A8DC) {
            if (field_802C1900->x > g_player_controller->actor->x) return 0x8000;
            return 0x4000;
        }
        return 0x5555;
    }
    if (o->actor->x > c->actor->x) return 0x8000;
    return 0x4000;
}
