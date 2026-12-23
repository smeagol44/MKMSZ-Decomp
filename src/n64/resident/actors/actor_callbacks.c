#include "action_calls.h"
extern void player_run_standing_kick(u16, u16, u16, u16);
extern void throw_run_by_kind(void), fighter_turn_in_place(void), fighter_land_vertical_jump(void);
extern void fighter_wait_for_opponent_action(void), sfx_play_enemy_voice(void), sfx_play_player_voice(void);
extern u32 field_800C11D8;

void sfx_play_fighter_voice(void)
{
    if (g_current_controller != g_player_controller) sfx_play_enemy_voice();
    else sfx_play_player_voice();
}

void throw_action_process(void)
{
    throw_run_by_kind();
    action_exit(g_current_controller->actor);
}

void player_move_low_kick_record_1(void)
{
    action_begin(g_current_controller->actor);
    g_current_controller->strike_index = 1;
    player_run_standing_kick(1, 0x104, 14, 1);
}

void actor_stop_and_wait(Actor *actor, u16 ticks)
{
    actor_clear_motion(actor);
    controller_wait(ticks);
}

void player_toggle_pursuit_pause(void)
{
    field_800C11D8 ^= 1;
    action_exit(g_current_controller->actor);
}

void combo_entry_turn_right(void)
{
    fighter_turn_in_place();
    action_exit(g_current_controller->actor);
}

void combo_entry_turn_left(void)
{
    fighter_turn_in_place();
    action_exit(g_current_controller->actor);
}

void fighter_land_and_exit(void)
{
    fighter_land_vertical_jump();
    action_exit(g_current_controller->actor);
}

void action_end(void) { action_exit(g_current_controller->actor); }

void enemy_act_wait_for_opponent(void)
{
    fighter_wait_for_opponent_action();
    action_exit(g_current_controller->actor);
}
