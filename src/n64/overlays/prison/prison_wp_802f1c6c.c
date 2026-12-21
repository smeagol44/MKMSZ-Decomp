#include "action_calls.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;
extern Actor *field_802C1900;
extern int field_8009A8DC;
extern short prison_802F271E;
extern int prison_player_in_trigger(int);

void prison_wait_for_trigger_21_exit(void)
{
    prison_802F271E = 1;
    field_802C1900->flags &= ~0x20;
    while (prison_player_in_trigger(21) ||
           (scene_trigger[21].x + (scene_trigger[21].width >> 1)) << 8 < player_actor->x) {
        if (field_8009A8DC)
            controller_exit_current();
        controller_wait(8);
    }
    prison_802F271E = 0;
    field_802C1900->flags &= ~0x20;
    controller_exit_current();
}
