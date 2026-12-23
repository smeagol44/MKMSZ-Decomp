#include "inventory.h"
#include "action_calls.h"
extern u16 field_800A5FA0, field_802ECCC6;

int use_eye(void)
{
    Controller *c = g_player_controller;
    c->trait_flags |= PLAYER_EYE;
    c->actor->render |= 0x4000;
    c->actor->flags |= 0x2000;
    c->actor->red_scale = 0x20;
    c->actor->green_scale = 0x20;
    c->actor->blue_scale = 0x20;
    field_802ECCC6 |= ITEM_USE_EYE;
    field_800A5FA0 |= ITEM_USE_EYE;
    if (c->companion) {
        c->companion->render |= 0x4000;
        c->companion->flags |= 0x2000;
        c->companion->red_scale = 0x20;
        c->companion->green_scale = 0x20;
        c->companion->blue_scale = 0x20;
    }
    return CONSUME_ITEM;
}
