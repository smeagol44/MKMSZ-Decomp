#include "action_calls.h"
extern void player_directional_jump_tick(void);
extern void fighter_show_landing(void);
extern void transition_to_mapped_stage(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern byte *player_package;

void prison_player_leave_stage(void)
{
    int off;

    g_current_controller->action = 0x308;
    g_current_controller->args[4] = (u32)player_directional_jump_tick;
    g_current_controller->args[7] = 5;
    actor_run_airborne_motion(player_actor, 0x3C28F, -0xD28F5, 0x7851, 2, 0x1A);
    fighter_show_landing();
    player_actor->roll = -0x100;
    player_actor->flags &= ~0x10;
    g_player_controller->action = 0x30E;
    off = *(int *)(player_package + 0xAC);
    g_player_controller->animation_period = 2;
    g_player_controller->timer = 1;
    g_player_controller->stream = player_package + off;
    player_set_horizontal_velocity((byte *)player_actor, 0x90000);
    player_actor->velocity_y = -0x3D090;
    while (player_actor->x < 0xA4D800) {
        animation_rate_advance();
        controller_wait(2);
    }
    g_current_controller->arg0 = 1;
    controller_clone_alloc(0x15, transition_to_mapped_stage);
    for (;;) {
        animation_rate_advance();
        controller_wait(2);
    }
}
