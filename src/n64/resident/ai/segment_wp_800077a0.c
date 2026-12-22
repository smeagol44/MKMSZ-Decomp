#include "actors.h"
extern void action_begin(Actor *a);
extern void animation_select_stream(int, short);
extern void func_80028C68(void);
extern signed char func_80064FA4(void);
extern void func_80064B98(int, int, int, int, int);
extern void animation_play_phase(u16);
extern int strike_test_contact(int id, int mode);
extern int *field_800AF340[];
extern void func_80028794(int);
extern void animation_skip_phase(void);
void func_800077A0(u16 action, u16 index, short anim)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->field6A6 = action;
    action_begin(actor);
    animation_select_stream(0, anim);
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    animation_play_phase(3);
    if ((u16)strike_test_contact(field_800AF340[actor->field78][index], 0) == 0x8000) func_80028794(8);
    else func_80028794(12);
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(2);
}
