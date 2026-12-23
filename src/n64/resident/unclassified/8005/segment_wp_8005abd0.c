#include "action_calls.h"
extern void fighter_play_landing_sound(void);

void fighter_show_floor_impact(void)
{
    Actor *actor;

    actor = g_current_controller->actor;
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y;
    animation_select_second_phase(0x1E);
    animation_advance((byte *) actor);
    fighter_play_landing_sound();
}
