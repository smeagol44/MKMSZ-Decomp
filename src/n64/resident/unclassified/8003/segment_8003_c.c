#include "action_calls.h"
#include "action_view.h"
extern void actor_flip_facing(byte *actor);
extern int strike_query(int, int);
extern void animation_step_primary_at_word(u16 words, short index);
extern void animation_step_secondary_at_word(u16 words, short index);
extern int actor_faces_player(void);
extern void player_show_paired_overlay_effects(void);
extern void enemy_launch_ground_strike(void);

void water_god_appear_under_player(void)
{
    int temp_v1;

    g_current_controller->actor->x = g_player_controller->actor->x;
    player_show_paired_overlay_effects();
    gameplay_sfx_wrapper(0xF7, 0, (int) sfx_pan_from_view());
    animation_select_stream(1U, 1);
    animation_play_phase(2U);
    strike_query(strike_lists_by_kind[g_current_controller->actor->kind]->strike19, 0);
    animation_step_secondary_at_word(6U, 1);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, -0x70000, 0x7851, 4, -1);
    temp_v1 = difficulty + g_current_controller->difficulty_bias;
    if ((temp_v1 >= 4) && ((temp_v1 >= 7) || (random_permille(0x1F4) != 0x4000)) && (random_permille(0x2BC) != 0x4000)) {
        if ((actor_faces_player() & 0xFFFF) == 0x4000) {
            actor_flip_facing((byte *) g_current_controller->actor);
        }
        animation_step_primary_at_word(2U, 0);
        controller_wait(4);
        enemy_launch_ground_strike();
    }
}
