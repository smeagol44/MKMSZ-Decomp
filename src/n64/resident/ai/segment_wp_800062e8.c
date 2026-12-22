#include "actors.h"
extern void animation_select_stream(int, int);
extern void animation_advance(Actor *a);
extern void func_80028794(int);
extern void enemy_poll_reactions(void);
void func_800062E8(void)
{
    g_current_controller->saved_entry = func_800062E8;
    g_current_controller->action = 0x301;
    animation_select_stream(0, 4);
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    g_current_controller->stream += 8;
    animation_advance(g_current_controller->actor);
    func_80028794(2);
    enemy_poll_reactions();
    g_current_controller->stream = (byte *)g_current_controller->args[6] + 4;
    animation_advance(g_current_controller->actor);
    func_80028794(2);
    enemy_poll_reactions();
    g_current_controller->stream = (byte *)g_current_controller->args[6];
    animation_advance(g_current_controller->actor);
    func_80028794(2);
}
