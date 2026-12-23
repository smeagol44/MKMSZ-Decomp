/* Using, keeping and removing inventory items. */
#include "inventory.h"
#include "action_calls.h"

extern u16 active_items;
extern u16 items_to_consume;

int inventory_keep_item(void)
{
    return KEEP_ITEM;
}

int inventory_consume_item(void)
{
    return CONSUME_ITEM;
}

int use_eye(void)
{
    Controller *c = g_player_controller;
    c->trait_flags |= PLAYER_EYE;
    c->actor->render |= 0x4000;
    c->actor->flags |= 0x2000;
    c->actor->red_scale = 0x20;
    c->actor->green_scale = 0x20;
    c->actor->blue_scale = 0x20;
    items_to_consume |= ITEM_USE_EYE;
    active_items |= ITEM_USE_EYE;
    if (c->companion) {
        c->companion->render |= 0x4000;
        c->companion->flags |= 0x2000;
        c->companion->red_scale = 0x20;
        c->companion->green_scale = 0x20;
        c->companion->blue_scale = 0x20;
    }
    return CONSUME_ITEM;
}

void inventory_remove_all(int item)
{
    int i;
    for (i = 0; i < INVENTORY_SLOTS; i++) {
        if (g_live_inventory[i] == item)
            g_live_inventory[i] = INVENTORY_EMPTY;
    }
}
