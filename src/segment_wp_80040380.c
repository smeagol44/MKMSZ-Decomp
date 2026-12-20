#include "action_calls.h"
extern void func_80034C8C(Actor *a, int *left, int *right);
extern int func_800400E4(void);
extern void func_80064D08(int, int, int, signed char);
extern void func_8003FF70(void);
void func_80040380(void)
{
    int left, right;
    Actor *a;
    int i;
    a = g_current_controller->actor;
    func_80032880(a);
    g_current_controller->actor->field14 = 0;
    g_current_controller->actor->phase = 0xFFF80000;
    g_current_controller->actor->step = 0xFFFF0000;
    g_current_controller->field694 = a->y;
    gameplay_sfx_wrapper(0x152, 0, func_80064FA4());
    if (!func_800400E4())
        func_80064D08(0x164, 5, 0, func_80064FA4());
    controller_clone_alloc(0x100, func_8003FF70);
    for (i = 0; i < 4; i++) {
        animation_select_stream(1, 11);
        animation_play_phase(6);
    }
    controller_wait(0x28);
    actor_clear_motion(a);
    a->y = g_current_controller->field694;
    func_80034C8C(g_player_controller->actor, &left, &right);
    { Actor *pa = g_player_controller->actor;
    if (a->x < pa->x) {
        if (right < 0x1F5) a->x = pa->x - 0xAA00; else a->x = pa->x + 0xAA00;
    } else {
        if (left >= 0x1F5) a->x = pa->x - 0xAA00; else a->x = pa->x + 0xAA00;
    }
    }
    func_80031EF0(a);
    animation_select_stream(0, 0x21);
    animation_play_phase(1);
}
