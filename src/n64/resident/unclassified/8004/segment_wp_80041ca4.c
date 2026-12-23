#include "effect_spawn.h"
#include "action_calls.h"
extern void texture_release(int);
extern void actor_prioritize_current_draw(void);
extern int strike_test_contact_by_index(Actor *, int);
extern int actor_left_view(Actor *, int);
extern void sfx_play_random_sound(int, int, int, signed char);

void assassin_1_returning_projectile(void)
{
    int texture;
    int i;
    int result = 0x4000;
    int dx;
    spawn_effect_from_actor(g_current_controller->actor->kind, 1, 70, 30, 30, &texture, 0x33EDC);
    actor_prioritize_current_draw();
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x5C00;
        dx = 0x8000;
        g_current_controller->actor->velocity_x = -0xA0000;
    } else {
        g_current_controller->actor->x += 0x5C00;
        dx = -0x8000;
        g_current_controller->actor->velocity_x = 0xA0000;
    }
    animation_select_stream(1, 1);
    i = 0;
    do {
        if (result == 0x4000)
            result = strike_test_contact_by_index(g_current_controller->actor, 0x11) & 0xFFFF;
        animation_advance((byte *)g_current_controller->actor);
        i++;
        controller_wait(1);
        g_current_controller->actor->velocity_x += dx;
        if (!(i & 7))
            sfx_play_random_sound(0x182, 3, 0, sfx_pan_from_view());
    } while (!actor_left_view(g_current_controller->actor, 0x8C));
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
