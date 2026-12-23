#include "actors.h"
#include "action_view.h"
extern void enemy_end_action(void);
extern void controller_wait(int ticks);
extern void animation_start_primary(short index);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern int animation_advance(byte *);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern signed char sfx_pan_from_view(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern int strike_query(int, int);
extern void enemy_idle_for(int);
void monk_5_strike_sequence(void)
{
    Actor *a = g_current_controller->actor;
    int done = 0;

    action_begin(a);
    gameplay_sfx_wrapper(0x30, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_start_primary(0xE);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    if ((u16)strike_query(*(int *)strike_lists_by_kind[a->kind], 0) == 0x8000) {
        controller_wait(4);
        animation_play_phase(4);
        controller_wait(0x10);
        done = 1;
    } else
        controller_wait(4);
    if (!done) {
        animation_advance((byte *)g_current_controller->actor);
        if ((u16)strike_query(*(int *)strike_lists_by_kind[a->kind], 0) == 0x8000) {
            animation_play_phase(4);
            controller_wait(0x10);
            done = 1;
        } else
            controller_wait(4);
        if (!done) {
            animation_advance((byte *)g_current_controller->actor);
            if ((u16)strike_query(*(int *)strike_lists_by_kind[a->kind], 0) == 0x8000) {
                done = 1;
                controller_wait(0x10);
            } else
                controller_wait(4);
        }
    }
    animation_play_phase(4);
    if (done) enemy_idle_for(0xF0);
    enemy_end_action();
}
