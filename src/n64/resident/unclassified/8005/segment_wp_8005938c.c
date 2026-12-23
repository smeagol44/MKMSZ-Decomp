#include "action_calls.h"
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void reaction_preamble(int, int, int, int);
extern void blood_start_for_victim(void);
extern int controller_opponent_side(Controller *);
#define ABS(x) ((x) < 0 ? -(x) : (x))

void shinnok_decaying_push(void)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = actor->x;
    g_current_controller->args[7] = actor->y;
    g_current_controller->arg0 = actor->z;
    blood_start_for_victim();
    reaction_preamble(0, 0, 0, 0);
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x4F333);
    animation_select_stream(0, 0x1C);
    animation_advance((byte *)actor);
    controller_wait(2);
    animation_advance((byte *)actor);
    controller_wait(6);
    g_current_controller->args[6] = 10;
    do {
        controller_wait(1);
        {
            int speed = actor->velocity_x;
            actor_set_velocity_from_opponent(g_current_controller, actor, ABS(speed) - (ABS(speed) >> 6));
        }
    } while (--g_current_controller->args[6]);
    action_exit(actor);
}
