#include "action_calls.h"
#include "motion_status.h"

extern void reaction_preamble(int, int, int, int);
extern void animation_seek_before_terminator(void);
extern void actor_set_velocity_toward_opponent(Controller *, byte *, int);
extern void call_800328FC_live_a0(void);

void player_react_to_pulse(void)
{
    Actor *player = g_current_controller->actor;
    Controller *attacker = (Controller *)g_current_controller->field680;
    int offset, left, right, ticks;
    register int gap __asm__("$6");
    register int distance __asm__("$2");
    u32 rate, step, target, x;

    reaction_preamble(0, 0, 1, 0);
    player->flags |= 4;
    actor_clear_motion(player);
    animation_select_stream(0, 32);
    offset = -0x3C00;
    animation_seek_before_terminator();
    animation_advance((byte *)player);
    left = player->x;
    right = attacker->actor->x;
    step = 0x400;
    if (g_player_controller->actor->render & 0x10) {
        int swap = left;
        left = right;
        right = swap;
        offset = 0x3C00;
    }
    if (controller_motion_status(player) == MOTION_STATUS_ACTIVE) player->velocity_y = 0x20000;
    /* Compare in facing order. The chase samples both positions again
     * after each wait. The final oscillation keeps the same step phase. */
    if (left < right) {
        do {
            if (controller_motion_status(player) == MOTION_STATUS_CLEAR) player->velocity_y = 0;
            x = player->x;
            target = (u32)attacker->actor->x + offset;
            distance = target - x;
            if (distance < 0) distance = x - target;
            rate = (u32)distance << 3;
            __asm__("" :: "r"(rate));
            actor_set_velocity_toward_opponent(g_current_controller, (byte *)player, rate);
            controller_wait(1);
            g_current_controller->actor->x += step;
            {
                u32 here = player->x;
                u32 next = (u32)attacker->actor->x + offset;
                gap = next - here;
                step = -step;
                if (gap < 0) gap = here - next;
            }
            if (attacker->action == 0x610 || (attacker->control_flags & 4)) break;
            {
                register int close __asm__("$2") = gap <= 0xA00;
                if (close) break;
            }
        } while (1);
    }
    player->x = (u32)attacker->actor->x + offset;
    actor_face_opponent(player);
    ticks = 0;
    actor_clear_motion(player);
    do {
        controller_wait(1);
        g_current_controller->actor->x += step;
        step = -step;
    } while (attacker->action != 0x610 && !(attacker->control_flags & 4) && ++ticks < 20);
    /* No actor reload. The last context switch leaves the saved context
     * address in a0. The callee clears four words relative to it. */
    call_800328FC_live_a0();
}
