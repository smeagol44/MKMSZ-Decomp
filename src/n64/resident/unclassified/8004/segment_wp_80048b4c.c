#include "action_calls.h"
extern void func_80031CA8(Controller *, Actor *, int);
extern void func_80032734(Controller *, Actor *, int);
extern int func_80048A5C(int, int);
extern void func_800471C0(int, int, int);

void func_80048B4C(int arg0, int arg1)
{
    Actor *actor = g_current_controller->actor;
    int d, diff;
    diff = actor->x - g_player_controller->actor->x;
    if (diff < 0)
        diff = g_player_controller->actor->x - actor->x;
    d = diff >> 8;
    if (d >= 0x155) {
        animation_select_stream(0, 1);
        func_80031CA8(g_current_controller, actor, 0x18000);
        do {
            animation_advance((byte *)actor);
            if ((func_80048A5C(arg0, arg1) & 0xFFFF) == 0x8000)
                break;
            func_800471C0(arg0, arg1, 2);
            diff = actor->x - g_player_controller->actor->x;
            if (diff < 0)
                diff = g_player_controller->actor->x - actor->x;
            d = diff >> 8;
        } while (d >= 0x105);
    } else if (d < 0xFA) {
        animation_select_stream(0, 2);
        func_80032734(g_current_controller, actor, 0x18000);
        do {
            animation_advance((byte *)actor);
            if ((func_80048A5C(arg0, arg1) & 0xFFFF) == 0x8000)
                break;
            func_800471C0(arg0, arg1, 2);
            diff = actor->x - g_player_controller->actor->x;
            if (diff < 0)
                diff = g_player_controller->actor->x - actor->x;
            d = diff >> 8;
        } while (d < 0x190);
    }
    actor_clear_motion(actor);
    animation_select_stream(0, 0);
}
