#include "actors.h"

void func_800289E0(void) { g_current_controller->actor->flags |= 0x100; }

void func_80028BF4(void)
{
    Controller *c = g_current_controller;
    byte *stream = c->stream;
    c->stream += 4;
    c->timer = ((u16 *)stream)[1];
    c->field6A6 = c->timer;
}

void func_80034714(Actor *actor, signed char first, signed char second, signed char third)
{
    int i;
    for (i = 0; i < 4; i++) {
        actor->channels[0][i] = first;
        actor->channels[1][i] = second;
        actor->channels[2][i] = third;
    }
}

int func_8004DB3C(void)
{
    Controller *c = g_current_controller;
    if (c->field640->field6CC >= 3) c->field63C->flags |= 0x800;
    return 0x8000;
}

int func_8004DB70(void)
{
    g_current_controller->field63C->flags |= 0x800;
    return 0x8000;
}

void func_800625BC(void)
{
    Actor *actor = g_current_controller->actor;
    actor->phase += actor->step;
}

void func_80062B7C(Actor *actor)
{
#define SCALE_ROW(row, factor)                                             \
    actor->channels[row][0] = actor->channels[row][0] * actor->factor / 128; \
    actor->channels[row][1] = actor->channels[row][1] * actor->factor / 128; \
    actor->channels[row][2] = actor->channels[row][2] * actor->factor / 128; \
    actor->channels[row][3] = actor->channels[row][3] * actor->factor / 128
    SCALE_ROW(0, fieldFC);
    SCALE_ROW(1, fieldFE);
    SCALE_ROW(2, field100);
#undef SCALE_ROW
}
