#include "actors.h"
#include "inventory.h"
extern u32 stage_awards;
extern u16 field_800C2406;
extern int field_801AF414;
extern void func_8007EF30(int id);

int use_bridge_keys(void)
{
    int count = 0;
    int i;

    /* Exactly three matching slots suffice, even for duplicate IDs. */
    if ((field_800C2406 & 7) == 7) {
        for (i = 0; i < INVENTORY_SLOTS; i++) {
            if (g_live_inventory[i] >= ITEM_BRIDGE_FIRST && g_live_inventory[i] <= ITEM_BRIDGE_LAST)
                count++;
        }
        if (count == 3) {
            stage_awards = 7;
            func_8007EF30(field_801AF414);
        }
    }
    return KEEP_ITEM;
}
