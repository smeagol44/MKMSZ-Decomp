#include "inventory.h"
#include "action_calls.h"
extern u16 field_800A5FA0, field_802ECCC6;

int use_eye(void)
{
    Controller *c = g_player_controller;
    c->field6BC |= PLAYER_EYE;
    c->actor->render |= 0x4000;
    c->actor->flags |= 0x2000;
    c->actor->fieldFC = 0x20;
    c->actor->fieldFE = 0x20;
    c->actor->field100 = 0x20;
    field_802ECCC6 |= ITEM_USE_EYE;
    field_800A5FA0 |= ITEM_USE_EYE;
    if (c->companion) {
        c->companion->render |= 0x4000;
        c->companion->flags |= 0x2000;
        c->companion->fieldFC = 0x20;
        c->companion->fieldFE = 0x20;
        c->companion->field100 = 0x20;
    }
    return CONSUME_ITEM;
}
