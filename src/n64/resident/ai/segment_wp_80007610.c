#include "actors.h"
extern void controller_wait(int ticks);
extern int strike_test_contact(int id, int mode);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern void func_80028C68(void);
extern void actor_prioritize_current_draw(void);
extern signed char func_80064FA4(void);
extern void func_80064B98(int base, unsigned int n, int b, int c, int d);
extern int *field_800AF340[];

void func_80007610(u16 delay, u16 entry, u16 entry2, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->field6A6 = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    animation_play_phase(delay);
    if ((u16)strike_test_contact(field_800AF340[actor->field78][entry], 0) == 0x8000) controller_wait(10);
    else controller_wait(6);
    actor_prioritize_current_draw();
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    animation_play_phase(delay);
    if ((u16)strike_test_contact(field_800AF340[actor->field78][entry2], 0) == 0x8000) controller_wait(14);
    else controller_wait(delay);
}
