#include "action_calls.h"
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern int strike_query(int, int);
extern void animation_step_secondary_at_word(u16 words, short index);
extern void special_slide_recover(Actor *actor);
extern byte *strike_lists_by_kind[];
extern u16 strike_was_blocked;
void special_slide(void)
{
    Actor *a = g_current_controller->actor;
    g_current_controller->action = 0x210;
    action_begin(a);
    if (g_current_controller->actor->render & 0x10)
        player_set_horizontal_velocity((byte *)g_current_controller->actor, -0xACCCC);
    else
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0xACCCC);
    animation_select_stream(1, 2);
    animation_rate_init(2);
    g_current_controller->args[6] = 28;
    do {
        controller_wait(1);
        animation_rate_advance();
        if (g_current_controller->args[6] < 21 &&
            (strike_query(*(int *)(strike_lists_by_kind[a->kind] + 0x40), 0) & 0xFFFF) == 0x8000) {
            if (strike_was_blocked) break;
            animation_step_secondary_at_word(2, 2);
            player_set_horizontal_velocity((byte *)a, (int)a->velocity_x >> 1);
            controller_wait(3);
            actor_clear_motion(a);
            controller_wait(16);
            special_slide_recover(a);
        }
    } while (--g_current_controller->args[6] && a->velocity_x);
    actor_clear_motion(a);
    a->flags = (a->flags & ~8) | 4;
    g_current_controller->action = 0x613;
    controller_wait(22);
    special_slide_recover(a);
}
