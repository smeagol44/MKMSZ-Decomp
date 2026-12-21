#include "inventory.h"

int inventory_item_count(void)
{
    int count = 0;
    int slot;
    for (slot = 0; slot < INVENTORY_SLOTS; slot++) {
        if (g_live_inventory[slot] != INVENTORY_EMPTY)
            count++;
    }
    return count;
}

/* Leave the output untouched if every slot is empty. */
void inventory_find_first(int *first_slot)
{
    int slot = 0;
    if (g_live_inventory[0] != INVENTORY_EMPTY) {
        *first_slot = 0;
        return;
    }
next:
    if (++slot < INVENTORY_SLOTS) {
        if (g_live_inventory[slot] == INVENTORY_EMPTY)
            goto next;
        *first_slot = slot;
    }
}

int inventory_insert(int item)
{
    int inserted = 0;
    int slot;
    for (slot = 0; slot < INVENTORY_SLOTS; slot++) {
        if (g_live_inventory[slot] == INVENTORY_EMPTY) {
            g_live_inventory[slot] = item;
            inserted = 1;
            break;
        }
    }
    return inserted;
}

/* Clear the strength urn and IDs 13 through 46, preserving 12.
 * Unsigned subtraction keeps the empty sentinel outside this range. */
void stock_inventory_sanitizer(void)
{
    int slot;
    for (slot = 0; slot < INVENTORY_SLOTS; slot++) {
        int item = g_live_inventory[slot];
        if ((unsigned)(item - 13u) < 34) goto remove;
        if (item != ITEM_STRENGTH_URN) continue;
remove:
        g_live_inventory[slot] = INVENTORY_EMPTY;
    }
}

void stock_default_inventory_loader(void)
{
    int slot;
    for (slot = 0; slot < INVENTORY_SLOTS; slot++)
        g_live_inventory[slot] = g_default_inventory_template[slot];
}
