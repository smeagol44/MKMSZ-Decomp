#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern short scripted_uppercut_state;
extern Controller *field_802909E0;
#define ABSD(a, b) (((a) - (b)) < 0 ? ((b) - (a)) : ((a) - (b)))
int special_can_scripted_uppercut(void)
{
    short i;
    Actor *found = 0;
    Controller *c;
    Actor *a;

    if (scripted_uppercut_state == 2) {
        for (i = 0; i < 4; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (c) {
                a = c->actor;
                if (a->kind == 0x12 || a->kind == 0x1C) {
                    found = a;
                    break;
                }
            }
        }
        if (found && (found->render & 0x10) != (player_actor->render & 0x10)
            && ABSD(found->x, player_actor->x) > 0x8CFF
            && ABSD(found->x, player_actor->x) <= 0xA400
            && found->y == player_actor->y) {
            field_802909E0 = c;
            return 0x8000;
        }
    }
    return 0x4000;
}
