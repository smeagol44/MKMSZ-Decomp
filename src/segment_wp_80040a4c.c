#include "action_calls.h"
extern void func_80047160(u16, int, int, int, int, int *, int);
extern int func_80015F80(unsigned int n);
extern void texture_release(int id);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void func_8005DEF4(void);
void func_80040A4C(void)
{
    int texture;
    int vx, vy;
    func_80047160(12, 19, 0, 48, 48, &texture, 0x57A30);
    g_current_controller->args[4] = (u32)func_8005DEF4;
    g_current_controller->field684 = (Controller *)(g_current_controller->actor->y + 0x5A00);
    if (g_current_controller->field680 == -1)
        g_current_controller->actor->render |= 0x10;
    else
        g_current_controller->actor->render &= ~0x10;
    vx = (func_80015F80(0x30000) + 0x8000) * (int)g_current_controller->field680;
    vy = -0x70000 - func_80015F80(0x70000);
    animation_select_stream(1, 19);
    animation_advance((byte *)g_current_controller->actor);
    g_current_controller->field6B2 = 1;
    player_set_horizontal_velocity((byte *)g_current_controller->actor, vx);
    g_current_controller->actor->phase = vy;
    controller_wait(4);
    animation_select_second_phase(0x54);
    animation_play_phase(3);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
