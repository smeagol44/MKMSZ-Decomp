#include "action_calls.h"

extern void enemy_poll_reactions(void);
extern int decision_store_player_velocity_y(void);

/* This action records its own entry. The rate comes from the table in
 * the last argument slot, indexed by the actor kind. */
void decision_play_timed_stream(void)
{
    u16 ticks;
    g_current_controller->saved_entry = decision_play_timed_stream;
    g_current_controller->action = 0x309;
    g_current_controller->last_reacted_action = 0;
    animation_select_stream(0, 0x21);
    ticks = ((u16 *)g_current_controller->args[7])[g_current_controller->actor->kind];
    g_current_controller->arg0 = ticks;
    animation_rate_init(ticks);
    do {
        controller_wait(1);
        enemy_poll_reactions();
        animation_rate_advance();
    } while (*(u32 *)g_current_controller->stream);
    enemy_end_action();
}

u32 func_800085F0(void) { return g_current_controller->args[3]; }
u32 func_80008604(void) { return g_current_controller->args[3]; }

u32 func_80008618(void)
{
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->args[3] = g_current_controller->args[4];
    return g_current_controller->args[3];
}

int func_800086BC(void) { return 0x4000; }
int func_80008738(void) { return 0x4000; }

int decision_test_opponent_wait_2(void)
{
    if (g_current_controller->opponent->field6DE == 2) return 0x8000;
    return 0x4000;
}

int decision_test_actor_kind(u16 kind)
{
    if (g_current_controller->opponent_actor->kind == kind) return 0x8000;
    return 0x4000;
}

int decision_test_zero_player_action(void)
{
    if (!controller_other_player_action(g_current_controller)) return 0x8000;
    return 0x4000;
}

void func_80008E74(void) {}

/* The sample copies +18 into arg0 each time. Retail tests one sample
 * for sign and takes a second even on the nonnegative path. Negate in
 * unsigned arithmetic to preserve the INT_MIN result. */
int decision_test_phase_magnitude(void)
{
    if ((decision_store_player_velocity_y() < 0 ? (int)-(u32)decision_store_player_velocity_y() : decision_store_player_velocity_y()) > 0x1E147)
        return 0x4000;
    return 0x8000;
}
