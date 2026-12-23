#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern void animation_play_primary(u16, short);
extern void monk_drop_weapon(Actor *), grunt_drop_weapon(Actor *);
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern byte input_map_empty[];
void reaction_water_hazard(void)
{
    Actor *actor = g_current_controller->actor;
    monk_drop_weapon(actor);
    grunt_drop_weapon(g_current_controller->actor);
    actor_clear_motion(actor);
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    special_lock = 1;
    actor->acceleration_y = 0;
    if (g_current_controller == g_player_controller)
        pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0, 6, 5, 6);
    reaction_preamble(0, 0, 0, 0);
    controller_wait(30);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->arg0 = 0x39999;
    else
        g_current_controller->arg0 = -0x39999;
    player_set_horizontal_velocity((byte *)g_current_controller->actor, g_current_controller->arg0);
    animation_play_primary(6, 0x20);
    action_exit(g_current_controller->actor);
}
