/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "restart.h"
extern byte input_map_empty[];
extern void player_directional_jump_tick(void);
extern void fighter_show_landing(void);
extern void func_8007CB84(Process *, ...);
extern void pickup_action(void);
extern u32 saved_entry_count;

void prison_player_jump_in(void)
{

    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    player_actor->flags &= ~0x20;
    g_current_controller->action = 0x308;
    g_current_controller->args[4] = (u32) player_directional_jump_tick;
    g_current_controller->args[7] = 5;
    animation_select_stream(0U, 0x1A);
    g_current_controller->stream += 4;
    animation_advance((byte *) g_current_controller->actor);
    actor_run_airborne_motion(player_actor, 0x4B333, -0xB47AE, 0x7851, 2, -1);
    fighter_show_landing();
    player_actor->flags &= 0xFFFF7FFF;
    actor_clear_motion(player_actor);
    g_current_controller->request = 0;
    RESUME_WITH_TARGET(pickup_action);
}
