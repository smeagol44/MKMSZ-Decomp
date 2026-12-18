#include "action_calls.h"
#include "restart.h"
extern short field_802E83E0;
extern void func_80032734(Controller *c, Actor *a, int v);
extern void func_8003D350(void);
extern void func_8003D370(void);
extern void func_8004A0AC(void);
extern u16 func_8004CF3C(Actor *a, u16 index);
extern void func_800556A4(void);
extern void func_80064C18(int slot, int arg, int value);

void func_8003D3D4(void)
{
    int hit, pass;
    Actor *actor = g_current_controller->actor;
    g_current_controller->action = 0x20F;
    func_80032880(actor);
    func_8002FE54(0U, 4);
    func_80031070(3U);
    controller_wait(0xE);
    hit = 0x4000;
    func_80064C18(0x12, 0, (int) func_80064FA4());
    func_8002FE54(1U, 6);
    animation_advance((byte *) actor);
    actor->phase = -0x80000;
    actor->step = -0x10000;
    g_current_controller->field6B2 = 1;
    g_current_controller->field6BC |= 4;
    controller_wait(2);
    animation_advance((byte *) actor);
    controller_wait(4);
    animation_advance((byte *) actor);
    controller_wait(0x11);
    actor_clear_motion(actor);
    if (actor->x < g_player_controller->actor->x)
        actor->x = (u32)g_player_controller->actor->x - 1;
    else
        actor->x = (u32)g_player_controller->actor->x + 1;
    actor->phase = 0x50000;
    actor->step = 0xA000;
    field_802E83E0 = 0x60;
    do {
        if (hit != 0x8000)
            hit = func_8004CF3C(g_current_controller->actor, 0x13);
        if (hit == 0x8000) {
            if (actor->x < g_player_controller->actor->x)
                g_player_controller->actor->x = (u32)actor->x + 1;
            else
                g_player_controller->actor->x = (u32)actor->x - 1;
            if (g_player_controller->field6B2 == 1 || g_player_controller->actor->phase ||
                g_player_controller->actor->y != g_player_controller->floor_y)
                g_player_controller->actor->y = actor->y;
        }
        controller_wait(1);
    } while (actor->y < g_current_controller->floor_y);
    g_current_controller->field6BC &= 0xFFFB;
    actor_clear_motion(actor);
    actor->y = g_current_controller->floor_y;
    g_player_controller->actor->y = g_player_controller->floor_y;
    func_80030378(0x47);
    func_80031070(3U);
    func_8002E078((int) func_8003D370, g_player_controller);
    func_800556A4();
    controller_wait(0xA);
    if (hit == 0x8000) {
        pass = 0;
        do {
            if (pass == 1) {
                func_80032734(g_current_controller, actor, 0x60000);
            }
            func_8002FE54(1U, 6);
            func_80031070(3U);
            actor->phase = -0xA0000;
            actor->step = 0xC000;
            g_current_controller->field6B2 = 1;
            do {
                controller_wait(1);
            } while (actor->y < g_current_controller->floor_y);
            actor_clear_motion(actor);
            actor->y = g_current_controller->floor_y;
            if (pass == 1) {
                field_802E83E0 = 0;
                func_8002E078((int) func_8003D350, g_player_controller);
                RESUME(func_8004A0AC);
            }
            func_80030378(0x47);
            func_80031070(3U);
            func_80064C18(0x10, 0, (int) func_80064FA4());
            func_800556A4();
            if (pass != 1) {
                func_8002E078((int)func_8003D370, g_player_controller);
                controller_wait(10);
            } else {
                controller_wait(4);
            }
            pass++;
        } while (pass < 2);
        actor_clear_motion(actor);
        func_8002E078((int) func_8003D350, g_player_controller);
    }
    field_802E83E0 = 0;
}
