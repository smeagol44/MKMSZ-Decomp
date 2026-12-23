#include "action_calls.h"
extern int sqrt_unsigned_via_float(unsigned int);

void actor_remove_when_far(Controller *controller)
{
    Actor *actor = controller->actor;
    if (!actor->fieldDC && actor->field78 != 7) {
        int dx = (player_actor->x >> 8) - (actor->x >> 8);
        int dy = (player_actor->y >> 8) - (actor->y >> 8);
        int dz = (player_actor->z >> 8) - (actor->z >> 8);
        int xy = dx * dx + dy * dy;
        int result = sqrt_unsigned_via_float(xy + dz * dz);
        u16 action = controller->action;
        if (((action == 0x502) & (result > 0x1F400)) ||
            ((action != 0x502) & (result >= 0x601))) {
            actor_list_remove(controller->actor, &active_actors);
            controller_remove(controller);
        }
    }
}
