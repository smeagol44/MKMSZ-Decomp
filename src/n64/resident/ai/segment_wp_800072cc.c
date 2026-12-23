#include "actors.h"
extern void controller_wait(int ticks);
extern int func_8002BA04(int id, int mode);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern void func_80028C68(void);
extern int animation_advance(Actor *actor);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int base, unsigned int n, int b, int c, int d);
extern int *field_800AF340[];

void func_800072CC(u16 delay, u16 entry, u16 entry2, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->field6A6 = delay;
    action_begin(actor);
    animation_select_stream(0, index);
    func_80028C68();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    animation_play_phase(delay);
    if ((u16)func_8002BA04(field_800AF340[actor->field78][entry], 0) == 0x8000) controller_wait(10);
    else controller_wait(8);
    func_80028C68();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    animation_play_phase(delay);
    if ((u16)func_8002BA04(field_800AF340[actor->field78][entry2], 0) == 0x8000) controller_wait(delay);
    else controller_wait(8);
    animation_play_phase(delay);
    controller_wait(14);
    animation_advance(actor);
    controller_wait(4);
    animation_advance(actor);
    controller_wait(4);
}
