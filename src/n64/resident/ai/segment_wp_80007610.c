#include "actors.h"
extern void controller_wait(int ticks);
extern int strike_query(int id, int mode);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern void sfx_play_player_2_or_1d(void);
extern void actor_prioritize_current_draw(void);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int base, unsigned int n, int b, int c, int d);
extern int *strike_lists_by_kind[];

void enemy_strike_two_records_in_front(u16 delay, u16 entry, u16 entry2, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry], 0) == 0x8000) controller_wait(10);
    else controller_wait(6);
    actor_prioritize_current_draw();
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(delay);
    if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry2], 0) == 0x8000) controller_wait(14);
    else controller_wait(delay);
}
