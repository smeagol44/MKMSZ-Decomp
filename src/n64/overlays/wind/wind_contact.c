#include "action_calls.h"
#include "trigger_switch.h"

extern signed char field_802F688A, wind_802F60A0;
extern int field_802F688C;
extern int trigger_contains_actor(Actor *, int *);
extern Trigger *scene_trigger;

void wind_check_trigger_27_contact(void)
{
    Controller *other;
    int i;

    controller_wait(16);
    for (;;) {
        field_802F688C = 0;
        if (trigger_contains_actor(player_actor, (int *)&scene_trigger[27])) {
            field_802F688C = 1;
        } else {
            for (i = 0; i < 3; ++i) {
                other = controller_find_masked(i + 2, 0xFFFF);
                if (other && other->actor && trigger_contains_actor(other->actor, (int *)&scene_trigger[27])) {
                    field_802F688C = 1;
                    if (*(byte *)&field_802F688A && other->action != 0x610)
                        field_802F688C = 0;
                    break;
                }
            }
        }
        if (wind_802F60A0 && !field_802F688C)
            field_802F688A = 1;
        controller_wait(2);
    }
}
