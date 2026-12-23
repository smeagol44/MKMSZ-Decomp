/* Prison: player poses and movement special to this stage. */
#include "action_calls.h"
#include "restart.h"

extern byte input_map_empty[];
extern void player_directional_jump_tick(void);
extern void fighter_show_landing(void);
extern void pickup_action(void);
extern void transition_to_mapped_stage(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern byte *player_package;
extern int D_802F2698;
extern int D_802F269C;

void prison_track_player_position(void)
{
    player_actor->x = player_actor->previous_x = D_802F2698;
    player_actor->y = player_actor->previous_y = D_802F269C;
    for (;;) {
        D_802F2698 = player_actor->x;
        D_802F269C = player_actor->y;
        controller_wait(2);
    }
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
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

void prison_player_hold_capture(void)
{
    for (;;) {
        animation_rate_advance();
        controller_wait(2);
    }
}
