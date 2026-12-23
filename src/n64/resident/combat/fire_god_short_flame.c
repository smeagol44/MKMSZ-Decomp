#include "effect_spawn.h"
#include "action_calls.h"
#include "action_view.h"

extern void texture_release(int);
extern u16 strike_query(int, u16);

void fire_god_short_flame_process(void)
{
    int texture;
    int i;
    int state;
    spawn_effect_from_actor(g_current_controller->actor->kind, 13, 0x72, 0x8C, 0x78, &texture, 0x57A30);
    state = 0x4000;
    if (g_current_controller->args[1] == 0x10)
        g_current_controller->actor->x -= 0x5000;
    else
        g_current_controller->actor->x += 0x5000;
    animation_select_stream(1, 13);
    animation_play_phase(4);
    animation_rate_init(3);
    for (i = 0; i < 13; i++) {
        animation_rate_advance();
        controller_wait(1);
        if (state == 0x4000)
            state = strike_query(*(int *)((byte *)strike_lists_by_kind[g_current_controller->actor->kind] + 0x3C), 0);
    }
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
