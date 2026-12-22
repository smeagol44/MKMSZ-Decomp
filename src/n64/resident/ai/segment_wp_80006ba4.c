#include "actors.h"
#include "action_view.h"
extern void enemy_end_action(void);
extern void controller_wait(int ticks);
extern void animation_start_primary(short index);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern int animation_advance(byte *);
extern void func_80064B98(int, int, int, int, int);
extern signed char func_80064FA4(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern int strike_test_contact(int, int);
extern void enemy_idle_for(int);
void func_80006BA4(void)
{
    Actor *a = g_current_controller->actor;
    int done = 0;

    action_begin(a);
    gameplay_sfx_wrapper(0x30, 0, func_80064FA4());
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    animation_start_primary(0xE);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    if ((u16)strike_test_contact(*(int *)field_800AF340[a->field78], 0) == 0x8000) {
        controller_wait(4);
        animation_play_phase(4);
        controller_wait(0x10);
        done = 1;
    } else
        controller_wait(4);
    if (!done) {
        animation_advance((byte *)g_current_controller->actor);
        if ((u16)strike_test_contact(*(int *)field_800AF340[a->field78], 0) == 0x8000) {
            animation_play_phase(4);
            controller_wait(0x10);
            done = 1;
        } else
            controller_wait(4);
        if (!done) {
            animation_advance((byte *)g_current_controller->actor);
            if ((u16)strike_test_contact(*(int *)field_800AF340[a->field78], 0) == 0x8000) {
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
