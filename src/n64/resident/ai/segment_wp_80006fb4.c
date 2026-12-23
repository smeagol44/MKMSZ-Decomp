#include "actors.h"
extern void controller_wait(int ticks);
extern int strike_query(int id, int mode);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_select_second_phase(short index);
extern void animation_skip_phase(void);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern int *strike_lists_by_kind[];

void enemy_strike_repeatedly(u16 count, u16 delay, u16 entry, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    for (;;) {
        animation_play_phase(3);
        if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry], 0) == 0x4000 || --count == 0) {
            animation_select_second_phase(index);
            animation_skip_phase();
            animation_skip_phase();
            break;
        }
        controller_wait(g_current_controller->animation_period);
        animation_play_phase(3);
        if ((u16)strike_query(strike_lists_by_kind[actor->kind][entry], 0) == 0x4000 || --count == 0) {
            animation_select_second_phase(index);
            animation_skip_phase();
            animation_skip_phase();
            animation_skip_phase();
            break;
        }
        controller_wait(g_current_controller->animation_period);
    }
    animation_play_phase(3);
}
