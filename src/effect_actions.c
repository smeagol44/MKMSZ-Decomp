#include "action_calls.h"
typedef struct {
    byte pad[0x54];
    int field54;
    byte pad58[8];
    int field60;
} ActionView;
extern ActionView *field_800AF340[];
extern byte field_8009F988[];
extern void func_80064D08(int, int, int, signed char), func_80064B98(int, int, int, int, int);
extern int func_800400E4(void), func_8002BA04(int, int);
extern void func_80040224(void), func_80041B70(void), func_800412A0(void), func_80041E54(void),
    func_80045C10(void);
extern void func_800475D4(void), func_800476C0(void), func_80048228(void), func_8004BB64(void),
    func_8004CA70(void);
extern void func_800471C0(int, int, int), func_80044B34(int, int), func_80034578(void),
    func_8002B74C(void);
extern void actor_flip_facing(byte *), func_8004CBC4(Process),
    func_8004D1BC(int, int, int, Actor *);
extern void func_80030ED4(u16, short), actor_setup_1(u16, short);
extern void func_80047160(u16, int, int, int, int, int *, int), texture_release(int);

void func_80040164(void)
{
    int i;
    func_80032880(g_current_controller->actor);
    gameplay_sfx_wrapper(0x151, 0, func_80064FA4());
    if (!func_800400E4()) func_80064D08(0x164, 5, 0, func_80064FA4());
    controller_clone_alloc(0x800, func_80040224);
    for (i = 0; i < 3; i++) {
        func_8002FE54(1, 12);
        func_80031070(5);
    }
    controller_wait(7);
}
void func_80041328(void)
{
    int i;
    Actor *a;
    for (i = 0; i < 3; i++) {
        controller_wait(1);
        a = g_current_controller->actor;
        a->y = (u32)a->y + 256;
        controller_wait(1);
        a = g_current_controller->actor;
        a->y = (u32)a->y - 256;
        controller_wait(1);
        a = g_current_controller->actor;
        a->y = (u32)a->y - 256;
        controller_wait(1);
        a = g_current_controller->actor;
        a->y = (u32)a->y + 256;
    }
}
void func_80041ABC(void)
{
    Actor *a = g_current_controller->actor;
    func_80049F90(a);
    func_80031EF0(a);
    actor_flip_facing((byte *)a);
    gameplay_sfx_wrapper(0x13f, 0, func_80064FA4());
    controller_clone_alloc(0x800, func_80041B70);
    g_current_controller->args[4] = (u32)func_800412A0;
    func_800321D0(a, 0x90000, -0x4b333, 0x4b33, 3, 0x41);
    func_800328FC(a);
}
void func_80042590(void)
{
    func_80032880(g_current_controller->actor);
    func_80064D08(0x190, 2, 0, func_80064FA4());
    func_8002FE54(1, 0);
    func_80031070(5);
    func_80064D08(0x182, 3, 0, func_80064FA4());
    controller_clone_alloc(0x800, func_80041E54);
    func_80031070(5);
    controller_wait(60);
}
void func_80042690(void)
{
    int state = 0x4000, i = 0;
    func_80032880(g_current_controller->actor);
    func_80064D08(0x17f, 3, 0, func_80064FA4());
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_8002FE54(1, 5);
    func_80031070(3);
    do {
        if (state == 0x4000)
            state = (u16)func_8002BA04(
                field_800AF340[g_current_controller->actor->field78]->field54, 0);
        controller_wait(1);
    } while (++i < 5);
    func_80031070(3);
}
void func_80045E88(void)
{
    func_80032880(g_current_controller->actor);
    func_8002FE54(1, 6);
    func_80031070(4);
    controller_clone_alloc(0x800, func_80045C10)->field680 = (u32)g_current_controller;
    func_80031070(4);
    controller_wait(80);
    func_80031070(4);
}
void func_80047318(void)
{
    int texture;
    Actor *a;
    func_80047160(g_current_controller->actor->field78, 6, 0x7e, 40, 40, &texture, 0x2e66c);
    a = g_current_controller->actor;
    a->y = (u32)a->y + 0x5400;
    func_8002FE54(1, 4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    func_80028564();
}
void func_80047414(int a, int b)
{
    int i;
    controller_clone_alloc(0x800, func_80047318);
    for (i = 0; i < 5; i++)
        func_800471C0(a, b, 2);
}
void func_8004796C(void)
{
    Actor *a = g_current_controller->actor;
    int i;
    Controller *saved;
    actor_clear_motion(a);
    g_current_controller->action = 0x21;
    func_8002FE54(1, 1);
    animation_advance((byte *)a);
    i = 0;
    gameplay_sfx_wrapper(0x1e4, 0, func_80064FA4());
    controller_clone_alloc(0x800, func_800475D4)->field680 = (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    g_current_controller = saved->field648->field4;
    func_8002FE54(1, 2);
    g_current_controller = saved;
    func_8002FE54(1, 1);
    do {
        func_80044B34(-512, 512);
        controller_wait(2);
    } while (++i < 7);
    controller_clone_alloc(0x800, func_800476C0)->field680 = (u32)g_current_controller;
    func_80044B34(-512, 512);
    g_current_controller->action = 0;
    controller_wait(24);
    func_80034578();
    controller_wait(3);
    func_80030378(0x42);
    func_80031070(4);
    func_8002FE54(0, 0);
}
void func_8004851C(void)
{
    Actor *a = g_current_controller->actor;
    int i = 0;
    actor_clear_motion(a);
    g_current_controller->action = 0x21;
    func_8002FE54(1, 7);
    do {
        animation_advance((byte *)a);
        controller_wait(3);
    } while (++i < 4);
    animation_advance((byte *)a);
    gameplay_sfx_wrapper(0x1e3, 0, func_80064FA4());
    controller_clone_alloc(0x800, func_80048228);
    controller_wait(40);
    g_current_controller->action = 0;
    controller_wait(40);
    func_80030378(0x48);
    func_80031070(3);
    func_8002FE54(0, 0);
}
void func_80049F90(Actor *a)
{
    actor_clear_motion(a);
    func_80031EF0(a);
    a->flags |= 4;
    func_8002B74C();
    g_current_controller->field6BE |= 0x10;
    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
}
void func_8004B524(void)
{
    field_800BF308 = 0;
    func_800328FC(g_current_controller->actor);
}
void func_8004B584(void)
{
    Actor *updated;
    Actor *other = (Actor *)g_current_controller->args[6],
          *saved = g_current_controller->actor;
    g_current_controller->actor = other;
    animation_advance((byte *)other);
    g_current_controller->actor = saved;
    saved->tag = 0x700;
    if ((u16)func_8002BA04(field_800AF340[g_current_controller->actor->field78]->field60, 0) ==
        0x4000) {
        g_current_controller->actor->tag = 0;
        controller_wait(2);
        return;
    }
    g_current_controller->actor->tag = 0;
    updated = (Actor *)g_current_controller->args[6];
    g_current_controller->actor = updated;
    updated->flags |= 0x20;
    g_current_controller->actor = saved;
    func_8004CBC4(func_8004BB64);
    animation_advance((byte *)g_current_controller->actor);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5);
    func_8004B524();
}
void func_8004C9F0(void)
{
    Actor *a = g_current_controller->actor;
    func_8004D1BC(1, 6, 0, a);
    func_80030ED4(3, 0);
    func_80031070(2);
    func_8004CBC4(func_8004CA70);
    func_80031070(3);
    actor_setup_1(3, 0);
    func_800328FC(a);
}
