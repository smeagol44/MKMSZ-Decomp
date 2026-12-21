#include "inventory.h"
#include "actors.h"

int inventory_select_next(int *slot, int *visible_row)
{
    int i = *slot;
    int old_row = *visible_row;
    while (i < INVENTORY_SLOTS - 1) {
        i++;
        if (g_live_inventory[i] != INVENTORY_EMPTY) {
            (*visible_row)++;
            *slot = i;
            break;
        }
    }
    if (*visible_row == old_row) return 0x4000;
    return 0x8000;
}

int inventory_select_previous(int *slot, int *visible_row)
{
    int i = *slot;
    int old_row = *visible_row;
    while (i > 0) {
        i--;
        if (g_live_inventory[i] != INVENTORY_EMPTY) {
            (*visible_row)--;
            *slot = i;
            break;
        }
    }
    if (*visible_row == old_row) return 0x4000;
    return 0x8000;
}
