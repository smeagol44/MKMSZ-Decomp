#include "actors.h"
extern void action_begin(Actor *a);
extern void animation_select_stream(int, short);
extern void sfx_play_player_2_or_1d(void);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void animation_play_phase(u16);
extern int strike_query(int id, int mode);
extern int *strike_lists_by_kind[];
extern void controller_wait(int);
extern void animation_skip_phase(void);
void enemy_strike_once(u16 action, u16 index, short anim)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = action;
    action_begin(actor);
    animation_select_stream(0, anim);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(3);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][index], 0) == 0x8000) controller_wait(8);
    else controller_wait(12);
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(2);
}
