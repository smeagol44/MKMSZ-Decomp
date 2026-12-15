#include "action_calls.h"
extern short field_802E83E0;
extern u16 field_802ECD88;
extern int func_80015F80(int);
extern void func_8002B74C(void), func_8002B874(void), func_800303D8(void), func_8003044C(void);
extern void func_80064B98(int, int, int, int, int);
extern void func_80064D08(int, int, int, signed char);
extern void func_802F40B4(int, int), func_802F4128(int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern int func_8004CF3C(Actor *, int);
extern void func_802F360C(Actor *);
extern void func_802F4194(void), func_802F432C(void), func_802F448C(void);

/* Wind overlay functions (Task 8B W5). Names are analysis labels. */

/* Ternary magnitude test, as in the Task 7 PLAYER_WITHIN idiom. */
#define WITHIN(v, n) ((v) >= 0 ? (v) < (n) : -(v) < (n))

/* Observed: steers the actor toward a point 0x3C00 to the side of the player
 * and 0x1E00 above it, two frames per animation step, until both velocity
 * terms are within 0x4000 or func_8004CF3C returns 0x8000. Unless the result
 * was 0x4000 (or field_802ECD88 == 1) it then drives a scripted sequence on
 * both controllers, picks one of two branches with func_80015F80(1000) < 500,
 * and finally descends until y reaches the second argument - 0x1000.
 * a0 is never read; a1 is the floor bound. */
void func_802F4578(int unused, int floor)
{
    Actor *a = g_current_controller->actor;
    Controller *self = g_current_controller;
    int n, vx, vy, state, target_x, target_y, i;

    func_802F360C(a);
    func_8002FE54(1, 1);
    state = 0x4000;
    func_8002B874();
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    if (a->x < g_player_controller->actor->x)
        target_x = g_player_controller->actor->x - 0x3C00;
    else
        target_x = g_player_controller->actor->x + 0x3C00;
    target_y = g_player_controller->actor->y - 0x1E00;
    do {
        animation_advance((byte *)a);
        n = 0;
        do {
            if (state == 0x8000)
                goto done;
            state = func_8004CF3C(g_current_controller->actor, 0xB) & 0xFFFF;
            if (state == 0x8000)
                goto done;
            vx = (target_x - a->x) << 4;
            player_set_horizontal_velocity((byte *)a, vx);
            n++;
            vy = (target_y - a->y) << 5;
            a->phase = vy;
            controller_wait(1);
        } while (n < 2);
    } while (!WITHIN(vx, 0x4001) || !WITHIN(vy, 0x4001));
done:
    actor_clear_motion(a);
    if (state == 0x4000 || field_802ECD88 == 1)
        return;
    a->y -= 0x5A00;
    g_player_controller->field640 = g_current_controller;
    g_player_controller->field6B2 = 1;
    func_8002E078((int)func_802F448C, g_player_controller);
    g_current_controller = g_player_controller;
    func_8002FE54(0, 0x20);
    i = 0;
    func_8003044C();
    animation_advance((byte *)g_player_controller->actor);
    actor_clear_motion(g_player_controller->actor);
    g_current_controller = self;
    g_current_controller = g_player_controller;
    func_80031EF0(g_player_controller->actor);
    g_current_controller = self;
    field_802E83E0 = 0x3000;
    func_8002FE54(1, 8);
    func_80064D08(0x95, 3, 0, func_80064FA4());
    func_802F40B4(0xA, 0x64);
    animation_advance((byte *)a);
    controller_wait(4);
    func_802F40B4(-0xF, 0x55);
    animation_advance((byte *)a);
    controller_wait(4);
    func_802F40B4(-0x1E, 0x4B);
    animation_advance((byte *)a);
    controller_wait(4);
    g_current_controller->field6B2 = 0;
    g_player_controller->field6B2 = 0;
    a->phase = 0xFFEF0000;
    a->step = 0x5000;
    g_player_controller->actor->phase = 0xFFEF0000;
    g_player_controller->actor->step = 0x5000;
    do {
        animation_advance((byte *)a);
        n = 0;
        do {
            controller_wait(1);
            n++;
        } while (n < 4);
        i++;
    } while (i < 7);
    g_current_controller->field6B2 = 1;
    g_player_controller->field6B2 = 1;
    a->step = 1;
    g_player_controller->actor->step = 1;
    if ((u32)func_80015F80(1000) < 500) {
        func_80064D08(0x9A, 2, 0, func_80064FA4());
        func_8002FE54(1, 0xA);
        g_current_controller = g_player_controller;
        func_8002FE54(1, 0x16);
        g_current_controller = self;
        func_8002B74C();
        animation_advance((byte *)a);
        func_802F4128(0x1E, 0x50);
        controller_wait(8);
        animation_advance((byte *)a);
        func_802F40B4(0x32, 0);
        controller_wait(8);
        animation_advance((byte *)a);
        func_802F40B4(0x46, -0x3C);
        controller_wait(8);
        animation_advance((byte *)a);
        func_802F40B4(0x41, -0x46);
        controller_wait(0x1E);
        func_80030378(0x4B);
        animation_advance((byte *)a);
        controller_wait(3);
        animation_advance((byte *)a);
        controller_wait(3);
        animation_advance((byte *)a);
        func_8002E078((int)func_802F4194, g_player_controller);
        controller_wait(3);
        func_80030378(0x4B);
        func_800303D8();
        func_80031070(3);
    } else {
        func_80064D08(0x98, 2, 0, func_80064FA4());
        func_8002FE54(1, 9);
        g_current_controller = g_player_controller;
        func_8002FE54(1, 0x16);
        g_current_controller = self;
        animation_advance((byte *)a);
        g_player_controller->actor->render ^= 0x10;
        func_802F4128(-0x4B, 0x28);
        controller_wait(5);
        animation_advance((byte *)a);
        func_802F4128(-0x5A, -0x1E);
        controller_wait(5);
        animation_advance((byte *)a);
        func_802F4128(-0x14, -0x64);
        controller_wait(5);
        animation_advance((byte *)a);
        func_802F4128(0x64, -0x2D);
        controller_wait(5);
        animation_advance((byte *)a);
        func_802F4128(0x78, 0);
        controller_wait(5);
        func_8002E078((int)func_802F432C, g_player_controller);
    }
    field_802E83E0 = 0;
    controller_wait(0x28);
    func_8002FE54(1, 4);
    a->phase = 0x70000;
    do {
        animation_advance((byte *)a);
        controller_wait(3);
    } while (a->y < floor - 0x1000);
    func_8002FE54(1, 0);
}
