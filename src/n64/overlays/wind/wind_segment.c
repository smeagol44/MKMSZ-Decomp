/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "restart.h"
extern byte input_map_empty[];
extern void fighter_show_in_front(void);
extern void actor_apply_normal_palette(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void func_8007CB84(Process *, ...);
extern u32 saved_entry_count;
extern void wind_boss_decide();
extern int field_802F60AC;

void wind_boss_take_off(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    actor_clear_motion(temp_s0);
    actor_apply_normal_palette();
    temp_s0->flags |= 4;
    fighter_show_in_front();
    g_current_controller->control_flags |= 0x10;
    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    g_current_controller->action = 0x117;
    field_802F60AC = 1;
    g_current_controller->floor_y = temp_s0->y;
    sfx_play_random_sound(0x95, 3, 0, sfx_pan_from_view());
    animation_select_stream(1U, 3);
    animation_play_phase(3U);
    temp_s0->acceleration_y = 0x6000;
    temp_s0->velocity_y = 0xFFF30000 - ((temp_s0->y + 0xB9700) * 4);
    do {
        controller_wait(1);
    } while ((u32) temp_s0->y > 0xFFF39700U);
    temp_s0->y = -0xC6900;
    actor_clear_motion(temp_s0);
    g_current_controller->action = 0;
    g_current_controller->airborne_ticks = 1;
    RESUME_WITH_TARGET(wind_boss_decide);
}
