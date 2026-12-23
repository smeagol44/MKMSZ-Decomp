/* Fortress: player poses and movement special to this stage. */
#include "action_calls.h"

extern void actor_remove_attachments(void);
extern void actor_apply_normal_palette(void);
extern void controller_wait(int ticks);

void fortress_player_hold(void)
{
    for (;;) {
        controller_wait(2);
    }
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void fortress_stand_reaction(void)
{
    Actor *temp_v1;

    actor_clear_motion(g_current_controller->actor);
    actor_remove_attachments();
    actor_apply_normal_palette();
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x100;
    if (g_current_controller->action != 0x303)
{
        animation_select_stream(0U, 0x21);
        animation_play_phase(4U);
    }
    g_current_controller->action = 0x303;
    animation_select_stream(0U, 0);
    animation_play_phase(6U);
}
