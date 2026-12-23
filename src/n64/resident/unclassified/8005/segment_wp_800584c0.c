#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void animation_play_phase(u16);
extern void controller_wait(int);
void reaction_hold_get_up_pose(void)
{
    reaction_preamble(0, 0, 1, 0);
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(0, 0x1E);
    animation_play_phase(1);
    animation_play_phase(1);
    for (;;)
        controller_wait(0x100);
}
