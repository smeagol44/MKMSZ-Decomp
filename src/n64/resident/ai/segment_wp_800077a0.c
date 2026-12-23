#include "actors.h"
extern void action_begin(Actor *a);
extern void animation_select_stream(int, short);
extern void func_80028C68(void);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void animation_play_phase(u16);
extern int func_8002BA04(int id, int mode);
extern int *field_800AF340[];
extern void func_80028794(int);
extern void animation_skip_phase(void);
void func_800077A0(u16 action, u16 index, short anim)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->animation_period = action;
    action_begin(actor);
    animation_select_stream(0, anim);
    func_80028C68();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(3);
    if ((u16)func_8002BA04(field_800AF340[actor->kind][index], 0) == 0x8000) func_80028794(8);
    else func_80028794(12);
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(2);
}
