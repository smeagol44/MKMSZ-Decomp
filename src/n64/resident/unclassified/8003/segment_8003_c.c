#include "action_calls.h"
#include "action_view.h"
extern void actor_flip_facing(byte *actor);
extern int strike_test_contact(int, int);
extern void animation_step_primary_at_word(u16 words, short index);
extern void animation_step_secondary_at_word(u16 words, short index);
extern int func_800343E8(void);
extern void func_8003DE58(void);
extern void enemy_launch_ground_strike(void);

void func_8003D908(void)
{
    int temp_v1;

    g_current_controller->actor->x = g_player_controller->actor->x;
    func_8003DE58();
    gameplay_sfx_wrapper(0xF7, 0, (int) func_80064FA4());
    animation_select_stream(1U, 1);
    animation_play_phase(2U);
    strike_test_contact(field_800AF340[g_current_controller->actor->field78]->field4C, 0);
    animation_step_secondary_at_word(6U, 1);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, -0x70000, 0x7851, 4, -1);
    temp_v1 = difficulty + g_current_controller->field6D0;
    if ((temp_v1 >= 4) && ((temp_v1 >= 7) || (random_permille(0x1F4) != 0x4000)) && (random_permille(0x2BC) != 0x4000)) {
        if ((func_800343E8() & 0xFFFF) == 0x4000) {
            actor_flip_facing((byte *) g_current_controller->actor);
        }
        animation_step_primary_at_word(2U, 0);
        controller_wait(4);
        enemy_launch_ground_strike();
    }
}
