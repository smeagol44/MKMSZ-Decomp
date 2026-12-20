#include "actors.h"
#define FI(p, o) (*(int *)((byte *)(p) + (o)))
typedef struct { int w[0x45]; } Blk114;
typedef struct { int w[0x10]; } Blk40;
extern int field_800C11A0;
extern byte field_80111C98[];
extern int func_80015F80(unsigned int n);
extern int func_80015FD8(int limit);
extern void func_80024650(Actor *a, void *head);
extern void actor_list_remove(Actor *a, Actor **head);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);

void func_8006085C(void)
{
    byte *c = (byte *)g_current_controller;
    int a6, a7, a4;
    byte *other;
    int x, y, i;
    byte *src;
    Actor *a;

    a6 = FI(c, 0x714);
    FI(c, 0x6B4) = field_800C11A0 + 0xD800;
    a7 = FI(c, 0x718);
    a4 = FI(c, 0x704);
    other = *(byte **)(c + 0x6F4);
    y = 0x40000 - func_80015F80(0xE0000);
    x = func_80015FD8(0x40000);
    src = *(byte **)((byte *)g_current_controller + 0x6E0);
    a = actor_alloc();
    if (a == 0)
        controller_exit_current();
    *(Blk114 *)((byte *)a + 4) = *(Blk114 *)(src + 4);
    func_80024650(a, field_80111C98);
    FI(a, 0x14) = x;
    FI(a, 0x18) = y;
    FI(a, 0x2C) = a6;
    FI(a, 0x30) = a7;
    FI(a, 0x34) = a4;
    for (i = 0; i < 16; i++) {
        *(Blk40 *)((byte *)a + 0x60) = *(Blk40 *)(src + 0x60);
        FI(a, 0x18) += 0x8000;
        *(short *)((byte *)a + 0xFA) = 0;
        FI(a, 0x64) &= ~0x20;
        controller_wait(3);
    }
    actor_list_remove(a, (Actor **)field_80111C98);
    FI(other, 0x680) -= 1;
    controller_exit_current();
}
