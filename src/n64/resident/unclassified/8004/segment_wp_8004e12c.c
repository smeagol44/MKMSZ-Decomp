#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_wait(int ticks);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void animation_play_primary(u16 ticks, short index);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void action_exit(Actor *);
extern void reaction_preamble(int, int, int, int);
extern void fighter_land_hard(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern byte D_802F535C[];
void reaction_overlay_effect(void)
{
    Actor *a = g_current_controller->actor;
    int i;
    int x = a->x;
    g_current_controller->args[6] = (a->render & 0x10) ? x - 1 : x + 1;
    reaction_preamble(2, 0, 0, 0);
    gameplay_sfx_wrapper(0xC7, 0, sfx_pan_from_view());
    g_current_controller->arg0 = 3;
    g_current_controller->arg1 = (struct Pickup *)g_current_controller->actor;
    controller_clone_alloc(0x15, (Process)D_802F535C);
    if (!g_current_controller->airborne_ticks) {
        animation_play_primary(2, 0x20);
    } else {
        for (i = 0; i < 3; i++) {
            controller_wait(2);
            controller_wait(2);
        }
        if (a->render & 0x10) {
            player_set_horizontal_velocity((byte *)a, 0x39999);
        } else {
            player_set_horizontal_velocity((byte *)a, -0x39999);
        }
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
        fighter_land_hard();
    }
    action_exit(a);
}
