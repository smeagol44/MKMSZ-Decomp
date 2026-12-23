#include "actors.h"
#include "inventory.h"

extern u32 stage_awards;
extern u16 usable_key_mask;
extern int field_801AF414;
extern void wess_play_event(int id);

int use_bridge_keys(void)
{
    int count = 0;
    int i;

    /* Exactly three matching slots suffice, even for duplicate IDs. */
    if ((usable_key_mask & 7) == 7) {
        for (i = 0; i < INVENTORY_SLOTS; i++) {
            if (g_live_inventory[i] >= ITEM_BRIDGE_FIRST && g_live_inventory[i] <= ITEM_BRIDGE_LAST)
                count++;
        }
        if (count == 3) {
            stage_awards = 7;
            wess_play_event(field_801AF414);
        }
    }
    return KEEP_ITEM;
}

int use_fire_keys(void)
{
    int count = 0;
    int i;

    /* Exactly three matching slots suffice, even for duplicate IDs. */
    if ((usable_key_mask & 7) == 7) {
        for (i = 0; i < INVENTORY_SLOTS; i++) {
            if (g_live_inventory[i] >= ITEM_FIRE_FIRST && g_live_inventory[i] <= ITEM_FIRE_LAST)
                count++;
        }
        if (count == 3) {
            wess_play_event(field_801AF414);
            stage_awards = 7;
        }
    }
    return KEEP_ITEM;
}
