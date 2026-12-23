#include "action_calls.h"
extern Process block_hook_by_kind[];
/* Register view. The maintained callee consumes just the first word. */
extern void actor_push_from_opponent(int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void reaction_preamble(int, int, int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void call_800328FC_live_a0(void);
extern byte field_802C1B64;

void reaction_run_block_hook(void)
{
    block_hook_by_kind[g_current_controller->args[6]]();
}

void reaction_push_attacker_velocity(void)
{
    actor_push_from_opponent(0x30000, 0x30000, 0);
}

void reaction_return_at_once(void) {}

void reaction_held_push(void)
{
    int ticks;

    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->action = 0x61D;
    animation_select_second_phase(0x20);
    ticks = 0;
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x30000);
    animation_rate_init(3U);
    do {
        ticks += 1;
        animation_rate_advance();
        controller_wait(1);
    } while (ticks < 0x14);
    g_current_controller->action = 0;
    actor_clear_motion(g_current_controller->actor);
    /* No reload here. Stock actor_clear_motion and its callee 8002B1EC
     * preserve a0. This linker alias records that specific call sequence. */
    call_800328FC_live_a0();
}

void debris_tick_airborne(void)
{
    Actor *actor;
    int remaining;

    remaining = g_current_controller->field69C - 1;
    g_current_controller->field69C = remaining;
    if ((remaining <= 0) || (field_802C1B64 != 0)) {
        g_current_controller->floor_y = 0x81000000;
    }
    actor = g_current_controller->actor;
    actor->velocity_y += actor->acceleration_y * 2;
}
