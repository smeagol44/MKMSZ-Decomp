#include "actors.h"
extern int field_8011200C;
extern int field_8009F7C0[];
extern int func_80074FBC(int n);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void func_80062FF0(void);

void func_8002E104(Controller *c, u16 amount)
{
    int before, after, reward;
    u16 old;

    before = func_80074FBC(field_8011200C);
    reward = amount * field_8009F7C0[c->actor->field78] >> 8;
    if (reward <= 0)
        reward = 1;
    old = *(u16 *)((byte *)c + 0x6C6);
    field_8011200C += reward;
    *(u16 *)((byte *)c + 0x6C6) = old + (amount * field_8009F7C0[c->actor->field78] >> 8);
    after = func_80074FBC(field_8011200C);
    if (before < after)
        controller_clone_alloc(0x100, func_80062FF0)->field680 = after;
}
