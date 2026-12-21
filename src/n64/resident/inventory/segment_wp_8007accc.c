#include "inventory.h"

void inventory_remove_all(int item)
{
    int i;
    for (i = 0; i < INVENTORY_SLOTS; i++) {
        if (g_live_inventory[i] == item)
            g_live_inventory[i] = INVENTORY_EMPTY;
    }
}
