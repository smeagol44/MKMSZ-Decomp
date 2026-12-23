/* Enemy processes: entering, restarting and per-kind setup. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "restart.h"
#include "actors.h"

extern int enemy_reset_words[];
extern u16 field_802E82B0;
extern void enemy_start_kind_cameras(void);
extern void enemy_enter_with_traits();
extern void enemy_enter();
extern void enemy_apply_kind_traits(void);
extern void enemy_decide();
extern void enemy_jump_then_play_stream();
extern void enemy_act_approach_or_kind_move(void);
extern void enemy_step_back_until(int, int *);
extern void decision_test_player_landing_106(void);
extern short difficulty;
extern void fast_monk_sprint_or_clear(void);
extern void enemy_run_random_action(u32);
extern void enemy_reappear_near_player(void);
extern byte D_8009A88C[];
extern Controller *controller_clone_alloc(int type, Process entry);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void gameplay_sfx_wrapper(int, int, int);
extern void sfx_stop_descriptor(int);
extern signed char sfx_pan_from_view(void);
extern void camera_track_opponent(void);
extern void shinnok_proximity_effect_begin(void);
extern int decision_always_no_as_player(void);
extern void enemy_block(void);
extern void enemy_block_or_jump_on_landing_strike(void);
extern int decision_always_no_b(void);
extern void enemy_block_low(void);
extern void enemy_restart_jump_away(void);
extern u16 field_802C19CE;
extern int traits_by_kind[];
extern void actor_clear_motion(Actor *a);
extern void fighter_loop_idle(void);
extern int strike_query(int id, int mode);
extern int *strike_lists_by_kind[];

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void enemy_enter_with_cameras(void)
{

    enemy_start_kind_cameras();
    RESUME(enemy_enter_with_traits);
}

void enemy_enter_with_traits(void)
{

    enemy_apply_kind_traits();
    RESUME(enemy_enter);
}

void enemy_enter(void)
{

    RESUME(enemy_decide);
}

void enemy_restart_jump_without_callback(void)
{

    g_current_controller->args[7] = 0;
    RESUME(enemy_jump_then_play_stream);
}

void enemy_restart_if_strike_connects(u16 index, Process entry)
{
    if ((u16)strike_query(strike_lists_by_kind[g_current_controller->actor->kind][index], 1) != 0x4000) {
        byte *stack;
        SAVE_ENTRY();
        g_current_controller->saved_entry = entry;
        stack = (byte *)g_current_controller + 0x620;
        g_current_controller->sp = stack;
        g_current_controller->saved = stack;
        g_current_controller->entry = entry;
        func_8007CB84(&g_current_controller->entry);
    }
}

void enemy_resume_idle(void)
{
    actor_clear_motion(g_current_controller->actor);
    g_current_controller->args[3] = (u32)g_current_controller->stream;
    fighter_loop_idle();
    animation_advance(g_current_controller->actor);
    g_current_controller->stream -= 4;
    while (*(u32 *)g_current_controller->stream == 8)
        g_current_controller->stream += 20;
    g_current_controller->args[2] = (u32)g_current_controller->stream + 4;
    while (*(u32 *)(g_current_controller->args[2] - 4) != 1)
        g_current_controller->args[2] += 4;
    g_current_controller->args[2] -= 8;
    if (g_current_controller->args[3] >= (u32)g_current_controller->stream
        && g_current_controller->args[3] <= g_current_controller->args[2])
        g_current_controller->stream = (byte *)g_current_controller->args[3];
}

void enemy_apply_kind_traits(void)
{
    g_current_controller->control_flags &= ~1;
    field_802C19CE = 2;
    g_current_controller->trait_flags |= traits_by_kind[g_current_controller->actor->kind];
}

void enemy_kind_7_enter(void)
{

    enemy_step_back_until(0x40, &decision_test_player_landing_106);
    RESUME_WITH_TARGET(enemy_act_approach_or_kind_move);
}

void enemy_restart_block_or_jump(void)
{
    if ((u16)decision_always_no_as_player() == 0x8000)
        RESUME_WITH_TARGET(enemy_block)
    else
        RESUME_WITH_TARGET(enemy_block_or_jump_on_landing_strike)
}

void enemy_restart_jump_away_always(void)
{
    if ((u16)decision_always_no_b() == 0x8000)
        RESUME_WITH_TARGET(enemy_block_low)
    else
        RESUME_WITH_TARGET(enemy_restart_jump_away)
}

void enemy_start_kind_cameras(void)
{
    Controller *c;
    int i;
    u16 t;
    if (g_current_controller->actor->kind == 12) {
        sfx_stop_descriptor(0x14A);
        gameplay_sfx_wrapper(0x14A, 0, sfx_pan_from_view());
        c = controller_clone_alloc(0x51, camera_track_opponent);
        c->field680 = 600;
        *(int *)&c->field684 = 750;
    }
    if (g_current_controller->actor->kind == 0x1D) {
        for (i = 0; i < 2; i++) {
            u16 type = i + 2;
            if (!controller_find_masked(type, 0xFFFF) && g_current_controller->type != i + 2) {
                controller_clone_alloc(type, shinnok_proximity_effect_begin)->field694 = (u32)g_current_controller;
                break;
            }
        }
    }
    t = g_current_controller->actor->kind;
    if (t == 11 || t == 27 || t == 29) {
        c = controller_clone_alloc(0x51, camera_track_opponent);
        c->field680 = 0x200;
        *(int *)&c->field684 = 800;
    }
    t = g_current_controller->actor->kind;
    if (t == 13 || t == 28 || t == 19) {
        c = controller_clone_alloc(0x51, camera_track_opponent);
        c->field680 = 0x200;
        *(int *)&c->field684 = 600;
    }
}

void enemy_run_kind_preamble(void)
{
    Actor *a = g_current_controller->actor;
    if (a->kind == 10) {
        fast_monk_sprint_or_clear();
    } else if (a->kind == 11 && (a->flags & 0x20)) {
        a->flags &= ~0x20;
        if (difficulty < 3) RESUME(enemy_reappear_near_player);
        enemy_run_random_action((u32)D_8009A88C);
    }
}

void fighter_park_for_other_class(void)
{
    Actor *temp_v0;

    if (((field_802E82B0 != 0) & (field_802E82B0 != 3)) && (field_802E82B0 != g_current_controller->type))
{
        temp_v0 = g_current_controller->actor;
        temp_v0->flags &= ~0x10;
loop_3:
        controller_wait(0x40);
        goto loop_3;
    }
}

void enemy_state_reset(void)
{
    enemy_reset_words[0] = 1;
    enemy_reset_words[1] = -1;
    enemy_reset_words[2] = 0;
    enemy_reset_words[3] = 0;
}
