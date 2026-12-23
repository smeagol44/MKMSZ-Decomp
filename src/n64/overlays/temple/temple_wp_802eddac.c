#include "action_calls.h"
#include "restart.h"
extern byte input_map_empty[];
extern void player_directional_jump_tick(void);
extern void run_particle_emitter(void);
extern void temple_play_intro(void);
extern void fighter_show_landing(void);
extern void pickup_action(void);
extern int D_802F19DC[];

void temple_run_opening_leap(void)
{
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    g_current_controller->action = 0x308;
    g_current_controller->args[4] = (u32)player_directional_jump_tick;
    g_current_controller->args[7] = 5;
    D_802F19DC[12] = 0x20;
    g_current_controller->arg0 = (u32)D_802F19DC;
    controller_clone_alloc(0x15, run_particle_emitter);
    gameplay_sfx_wrapper(0x34, 0, sfx_pan_from_view());
    actor_run_airborne_motion(player_actor, 0xD28F5, -0xB47AE, 0x7851, 2, 0x1A);
    fighter_show_landing();
    player_actor->flags &= 0xFFFF7FFF;
    controller_clone_alloc(0x15, temple_play_intro);
    actor_clear_motion(player_actor);
    g_current_controller->request = 0;
    RESUME_WITH_TARGET(pickup_action);
}
