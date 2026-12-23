/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void enemy_poll_until_no(int, int *);
extern void decision_test_no_projectile(void);
extern void enemy_wait_while_player_attacks(int);
extern void fighter_enter_block(void);
extern void enemy_wait_until_yes(int, int *);
extern void enemy_counter_with_roundhouse(void);
extern void enemy_pursue(void);
extern void enemy_act_play_three_frames(void);
extern void player_enter_crouch(void);

void enemy_wait_for_projectile(void)
{
    enemy_poll_until_no(0x50, &decision_test_no_projectile);
}

void enemy_avoid_projectile(void)
{
    if (g_current_controller->trait_flags & 0x80)
{
        enemy_wait_while_player_attacks(5);
    } else {
        enemy_poll_until_no(0x30, &decision_test_no_projectile);
        fighter_enter_block();
        enemy_wait_until_yes(0x50, &decision_test_no_projectile);
    }
    enemy_end_action();
}

void enemy_counter_or_wait_projectile(void)
{
    enemy_counter_with_roundhouse();
    enemy_poll_until_no(0x30, &decision_test_no_projectile);
    enemy_pursue();
}

void enemy_track_projectile_longer(void)
{
    player_enter_crouch();
    enemy_wait_for_player_attack();
    enemy_wait_until_yes(0x50, &decision_test_no_projectile);
    enemy_act_play_three_frames();
}
