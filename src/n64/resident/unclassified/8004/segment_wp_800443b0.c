#include "action_calls.h"
extern int controller_opponent_side(Controller *);
extern void effect_fall_mirrored_pair(void);
extern void controller_remove_masked(u16 type, u16 mask);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);

void reaction_thrown_into_background(void)
{
    int i, flag;
    sfx_play_kind_sound(12, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    flag = 0;
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, effect_fall_mirrored_pair);
    g_current_controller->airborne_ticks = 1;
    g_current_controller->action = 0x504;
    g_current_controller->control_flags |= 4;
    g_current_controller->actor->flags &= ~0x10;
    if (g_current_controller->actor->render & 0x10)
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0x14000);
    else
        player_set_horizontal_velocity((byte *)g_current_controller->actor, -0x14000);
    g_current_controller->actor->velocity_y = -0x100000;
    animation_select_stream(0, 30);
    animation_rate_init(4);
    for (i = 0; i < 100; i++) {
        animation_rate_advance();
        controller_wait(1);
        g_current_controller->actor->velocity_y += 0xC000;
        if (((int)g_current_controller->actor->velocity_y > 0) & !flag) {
            g_current_controller->actor->z += 0x3C00;
            g_current_controller->actor->layer += 13;
            flag = 1;
        }
    }
    actor_clear_motion(g_current_controller->actor);
    controller_remove_masked(0x70, 0xFFFF);
    g_current_controller->type = 0x15;
    for (;;) controller_wait(1);
}
