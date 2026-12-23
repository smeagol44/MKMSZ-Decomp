#include "action_calls.h"

extern void throw_store_pair_words(int, int, int, int), fighter_get_up_stub(void), throw_airborne_pair_partner(void);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void fighter_place_on_floor(void), fighter_play_landing_sound(void), fighter_get_up(int);

/* The first call forwards all four o32 words and incoming s4. Its stores
 * require a writable block at s4 + 0x690. No upstream route is known. */
void throw_airborne_pair_start(int first, int second, int third, int fourth)
{
    Actor *actor = g_current_controller->actor;
    throw_store_pair_words(first, second, third, fourth);
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x1CCCC);
    actor->velocity_y = -0x10EB85;
    actor->acceleration_y = 0x52B8;
    animation_select_stream(0, 30);
    animation_rate_init(15);
    do {
        controller_wait(1);
        animation_rate_advance();
    } while ((int)actor->velocity_y < 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 13, 13, 0x8000, 5, -1);
    fighter_place_on_floor();
    g_current_controller->floor_y = actor->y >> 16;
    install_action(g_current_controller->opponent, throw_airborne_pair_partner);
    fighter_play_landing_sound();
    animation_select_second_phase(30);
    animation_play_phase(4);
    controller_wait(32);
    fighter_get_up_stub();
    fighter_get_up(33);
}
