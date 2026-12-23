#include "trigger_switch.h"

extern int actor_bottom_fixed(Actor *);
extern int trigger_contains_actor(Actor *, int *);
extern int trigger_contains_y(int, Trigger *);
extern void controller_wait(int);
extern Controller *controller_find_masked(u16, u16);
extern Trigger *scene_trigger;
extern int scene_trigger_count;

void water_update_type_two_contact(void)
{
    Actor *actor;
    Controller *controller;
    int i;

    for (;;) {
        controller = controller_find_masked(2, 0xFFFF);
        if (!controller) {
            controller_wait(4);
            continue;
        }
        actor = controller->actor;
        actor->render &= ~0x800;
        for (i = 0; i < scene_trigger_count; i++) {
            if ((scene_trigger[i].flags & 0xFFF0) == 0x8050
                    && trigger_contains_actor(actor, (int *)&scene_trigger[i])
                    && scene_trigger[i].active
                    && trigger_contains_y((u32)actor_bottom_fixed(actor) - 0x10800, &scene_trigger[i])) {
                actor->draw_priority = 10;
                actor->render |= 0x800;
                break;
            }
        }
        controller_wait(4);
    }
}
