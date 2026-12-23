/* Reactions to a strike that meets a block. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "restart.h"
#include "actors.h"

void reaction_block_shake(short index, u16 count, u16 duration);

extern void reaction_preamble(int, int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void reaction_push_corner_after_one_hit(void);
extern void reaction_block_stun(int, int);
extern void sfx_play_block(void);
extern void reaction_push_corner_after_one_block(void);
extern void reaction_block_standard(int value);
extern void reaction_push_attacker_velocity(void);
extern void reaction_push_corner_after_three_blocks(void);
extern void reaction_block_long_push(void);
extern Process block_hook_by_kind[];
extern void reaction_hold_block_frame(int duration);
extern void combo_finish(void);
extern int fighter_is_low(void);
extern int controller_is_player(void);
extern void enemy_play_block_then_exit(void);
extern void player_process(void);

void reaction_run_block_hook(void)
{
    block_hook_by_kind[g_current_controller->args[6]]();
}

void reaction_block_push_slot_4(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_hit);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x48000);
    reaction_block_stun(4, 2);
}

void reaction_block_shake_and_stumble(void)
{
    reaction_preamble(1, 0, 0, 0);
    sfx_play_block();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x64CCC);
    reaction_block_shake(0xC, 3, 2);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_block_push_corner_1(void)
{
    sfx_play_block();
    reaction_block_standard((int) reaction_push_corner_after_one_block);
}

void reaction_block_pull(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, -0x2B333);
    reaction_block_stun(3, 2);
}

void reaction_block_one_shake(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_hit);
    reaction_block_stun(1, 2);
}

void reaction_block_one_shake_silent(void)
{
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_hit);
    reaction_block_stun(1, 2);
}

void reaction_block_two_shakes(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) &reaction_push_attacker_velocity);
    reaction_block_stun(2, 2);
}

void reaction_block_return(void)
{
    Controller *c;
    g_current_controller->combo_hits = 0;
    g_current_controller->hit_streak = 0;
    g_current_controller->xp_tally = 0;
    combo_finish();
    if ((u16)controller_is_player() == 0x4000) {
        RESUME_WITH_TARGET(enemy_play_block_then_exit);
        return;
    }
    if ((u16)fighter_is_low() == 0x8000) {
        c = g_current_controller;
        c->request = 0x14;
        if ((u32)(c->type - 2) < 2)
            saved_entries[saved_entry_count++] = c->saved_entry;
    } else {
        c = g_current_controller;
        c->request = 0x15;
        if ((u32)(c->type - 2) < 2)
            saved_entries[saved_entry_count++] = c->saved_entry;
    }
    {
        byte *stack;
        stack = (byte *)g_current_controller + 0x620;
        g_current_controller->saved_entry = player_process;
        g_current_controller->sp = stack;
        g_current_controller->saved = stack;
        g_current_controller->entry = player_process;
        func_8007CB84(&g_current_controller->entry, player_process);
    }
}

int fighter_block_slot(void) { int r; if ((fighter_is_low() & 0xFFFF) == 0x8000) r = 6; else r = 12; return r; }

void reaction_block_shake(short index, u16 count, u16 duration)
{
    Actor *actor;
    byte *stream;

    actor = g_current_controller->actor;
    animation_select_stream(0, index);
    stream = g_current_controller->stream;
    g_current_controller->stream = stream + 4;
    if (g_current_controller->actor->kind == 0x15)
        g_current_controller->stream = stream + 8;
    do {
        reaction_hold_block_frame(duration);
        reaction_hold_block_frame(duration);
        g_current_controller->stream -= 8;
    } while (--count);
    actor_clear_motion(actor);
}

void reaction_block_restart_long_push(void)
{

    RESUME(reaction_block_long_push);
}

void reaction_block_long_push(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_block);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x44666);
    reaction_block_stun(3, 2);
}

void reaction_block_hard_push(void)
{
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_one_block);
    sfx_play_block();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x52CCC);
    reaction_block_stun(3, 3);
}

void reaction_block_push_corner_a(void)
{
    reaction_preamble(1, (int) reaction_airborne_knockdown, 0, (int) reaction_push_corner_after_one_block);
    sfx_play_block();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void reaction_block_push_corner_b(void)
{
    reaction_preamble(1, (int) reaction_airborne_knockdown, 0, (int) reaction_push_corner_after_one_block);
    sfx_play_block();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void reaction_block_push_corner_3(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, (int) reaction_push_corner_after_three_blocks);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void reaction_block_stumble(void)
{
    sfx_play_block();
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}
