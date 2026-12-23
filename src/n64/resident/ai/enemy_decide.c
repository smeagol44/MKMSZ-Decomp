#include "action_calls.h"
#include "restart.h"
#include "moving_record.h"

extern void enemy_select_band(void);
extern void enemy_give_reacting_player_room(void);
extern void enemy_roll_idle(void);
extern void enemy_play_crouch_frames(void);
extern void enemy_turn_then_end(void);
extern void enemy_reset_reaction_memory(void);
extern int decision_test_player_in_reaction(void);
extern void enemy_poll_reactions(void);
extern void enemy_root_hook_stub(int);
extern void enemy_movement_hook_stub(void);
extern void enemy_run_kind_preamble(void);
extern void fighter_loop_idle(void);
extern int actor_faces_player(void);
extern int fighter_is_low(void);
extern void shinnok_proximity_effect_run(void);
extern void shinnok_decide(void);
extern void fighter_check_defeat(void);

void enemy_decide(void)
{
    if (g_current_controller->actor->kind == 0x1D) {
        if (g_current_controller->actor->tag == 0x40) {
            RESUME_WITH_TARGET(shinnok_proximity_effect_run);
        } else {
            RESUME_WITH_TARGET(shinnok_decide);
        }
    }
    g_current_controller->saved_entry = enemy_decide;
    if (g_current_controller->field69C != 0) {
        g_current_controller->field69C &= 0x7FFF;
        moving_records[g_current_controller->field69C].flags &= ~0x4000;
        g_current_controller->field69C = 0;
    }
    enemy_reset_reaction_memory();
    enemy_run_kind_preamble();
    enemy_movement_hook_stub();
    fighter_check_defeat();
    enemy_poll_reactions();
    fighter_loop_idle();
    if (!(g_player_controller->trait_flags & 0x1000) && ((actor_faces_player() & 0xFFFF) == 0x4000)) {
        RESUME_WITH_TARGET(enemy_turn_then_end);
    }
    enemy_root_hook_stub(0x10);
    if ((fighter_is_low() & 0xFFFF) == 0x8000) {
        enemy_play_crouch_frames();
    }
    enemy_roll_idle();
    if ((decision_test_player_in_reaction() & 0xFFFF) == 0x8000) {
        RESUME_WITH_TARGET(enemy_give_reacting_player_room);
        return;
    }
    if (g_player_controller->action == 0x502) {
        enemy_idle_random();
        return;
    }
    enemy_select_band();
}
