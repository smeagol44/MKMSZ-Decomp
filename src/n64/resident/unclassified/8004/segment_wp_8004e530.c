#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern byte *controller_opponent_side(Controller *);
extern void blood_start_for_victim(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
int abs(int);
#define ABS(x) ((x) < 0 ? -(x) : (x))
void reaction_light_stagger(void)
{
    Actor *a = g_current_controller->actor;
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = a->x;
    g_current_controller->args[7] = a->y;
    g_current_controller->arg0 = a->z;
    blood_start_for_victim();
    gameplay_sfx_wrapper(20, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(2, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 2, 0);
    actor_set_velocity_from_opponent(g_current_controller, a, 0x4F333);
    animation_select_stream(0, 28);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    controller_wait(6);
    g_current_controller->args[6] = 10;
    do {
        controller_wait(1);
        { int v = a->velocity_x; actor_set_velocity_from_opponent(g_current_controller, a, abs(v) - (ABS(v) >> 6)); }
    } while (--g_current_controller->args[6]);
    actor_clear_motion(a);
    action_exit(a);
}
