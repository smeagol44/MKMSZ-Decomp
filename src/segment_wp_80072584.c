#include "action_calls.h"
extern u16 field_800A5FA0, field_802ECCC6;

int func_80072584(void)
{
    Controller *c = g_player_controller;
    c->field6BC |= 0x1000;
    c->actor->render |= 0x4000;
    c->actor->flags |= 0x2000;
    c->actor->fieldFC = 0x20;
    c->actor->fieldFE = 0x20;
    c->actor->field100 = 0x20;
    field_802ECCC6 |= 1;
    field_800A5FA0 |= 1;
    if (c->field650) {
        ((Actor *)c->field650)->render |= 0x4000;
        ((Actor *)c->field650)->flags |= 0x2000;
        ((Actor *)c->field650)->fieldFC = 0x20;
        ((Actor *)c->field650)->fieldFE = 0x20;
        ((Actor *)c->field650)->field100 = 0x20;
    }
    return 1;
}
