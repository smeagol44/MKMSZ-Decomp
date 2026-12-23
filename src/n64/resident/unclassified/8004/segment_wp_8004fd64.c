#include "action_calls.h"
#include "motion_status.h"
extern void animation_play_primary(u16, short), reaction_preamble(int, int, int, int);
extern void sfx_play_hit_39_or_40(void), fighter_land_knockdown(void);
extern void effect_blood_unlimited(void);
extern void player_set_horizontal_velocity(byte *, u32);

void reaction_hazard_push_signed(void)
{
    Actor *actor = g_current_controller->actor;
    if (!g_current_controller->health)
        action_exit(actor);
    reaction_preamble(2, 0, 0, 0);
    sfx_play_hit_39_or_40();
    if (controller_motion_status(g_current_controller->actor) == MOTION_STATUS_ACTIVE) {
        if ((int)g_current_controller->args[6] > 0) {
            actor->render |= 0x10;
            player_set_horizontal_velocity((byte *)actor, 0x32666);
        } else {
            actor->render &= ~0x10;
            player_set_horizontal_velocity((byte *)actor, -0x32666);
        }
        g_current_controller->stream = (byte *)g_current_controller->args[6];
        g_current_controller->args[6] = actor->x + (actor->render & 0x10 ? -0x1E00 : 0x1E00);
        g_current_controller->arg0 = actor->z;
        g_current_controller->arg1 = 0;
        g_current_controller->args[0] = 0;
        controller_clone_alloc(0x15, effect_blood_unlimited);
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, -0x5A3D7, 0x7851, 5, 30);
        fighter_land_knockdown();
    } else {
        if ((int)g_current_controller->args[6] > 0) {
            actor->render |= 0x10;
            player_set_horizontal_velocity((byte *)actor, 0x1CCCC);
        } else {
            actor->render &= ~0x10;
            player_set_horizontal_velocity((byte *)actor, -0x1CCCC);
        }
        g_current_controller->stream = (byte *)g_current_controller->args[6];
        g_current_controller->args[6] = actor->x + (actor->render & 0x10 ? -0x1E00 : 0x1E00);
        g_current_controller->arg0 = actor->z;
        g_current_controller->arg1 = 0;
        g_current_controller->args[0] = 0;
        controller_clone_alloc(0x15, effect_blood_unlimited);
        animation_play_primary(4, 32);
    }
    action_exit(actor);
}
