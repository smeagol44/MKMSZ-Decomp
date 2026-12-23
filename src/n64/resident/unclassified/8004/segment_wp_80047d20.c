#include "action_calls.h"

typedef struct {
    byte pad[0x5C];
    int strike23;
    byte pad60[8];
    int strike26;
} EffView;
extern EffView *strike_lists_by_kind[];
extern int strike_query(int, int), actor_left_view(Actor *, int);
extern void shinnok_thrown_effect_impact(void), texture_release(int);
extern void actor_list_remove(Actor *, Actor **);
extern Actor *active_actors;

void shinnok_thrown_effect_flight(void)
{
    u16 r;
    Actor *a = g_current_controller->actor;
    if (a->render & 0x10) a->velocity_x = -0x60000; else a->velocity_x = 0x60000;
    animation_rate_init(3);
    while ((r = strike_query(strike_lists_by_kind[a->kind]->strike23, 0)) != 0x8000) {
        animation_rate_advance();
        controller_wait(1);
        if (actor_left_view(a, 0x46)) break;
    }
    if (r == 0x8000) shinnok_thrown_effect_impact();
    texture_release(a->owned_texture);
    actor_list_remove(a, &active_actors);
    controller_exit_current();
}
