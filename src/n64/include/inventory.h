#ifndef MKMSZ_INVENTORY_H
#define MKMSZ_INVENTORY_H

/* The stock inventory at 800A600C is sparse. Visible rows skip empty slots. */
enum { INVENTORY_EMPTY = -1, INVENTORY_SLOTS = 10 };
extern int g_live_inventory[INVENTORY_SLOTS];
extern int g_default_inventory_template[INVENTORY_SLOTS];
int inventory_item_count(void);
void inventory_find_first(int *slot);
int inventory_insert(int item);

/* IDs index the use table at 800A6268 and name table at 800A633C.
 * Selected IDs and range boundaries. Wind maps IDs 14, 15, 16 to masks 1, 4, 2. */
enum {
    ITEM_POTION = 1, ITEM_FORMULA = 2, ITEM_EYE = 3, ITEM_HERBS = 4,
    ITEM_HEALTH_URN = 5, ITEM_SHIELD = 6, ITEM_STRENGTH_URN = 11, ITEM_HEALER = 12,
    ITEM_MAP = 13, ITEM_WIND_CIRCLE = 14, ITEM_WIND_THREE_BARS = 15,
    ITEM_WIND_TRIANGLE = 16, ITEM_EARTH_FIRST = 17, ITEM_FIRE_FIRST = 23,
    ITEM_FIRE_LAST = 25, ITEM_PRISON_FIRST = 26, ITEM_BRIDGE_FIRST = 29,
    ITEM_BRIDGE_LAST = 31, ITEM_CRYSTAL_FIRST = 32, ITEM_AMULET = 35
};

/* After the indirect call the menu removes the selected slot
 * only for a nonzero return. Some effects succeed while retaining the item. */
enum { KEEP_ITEM = 0, CONSUME_ITEM = 1 };
enum { ITEM_USE_EYE = 1, ITEM_USE_FORMULA = 2, ITEM_USE_SHIELD = 4, ITEM_USE_STRENGTH = 8 };
enum { PLAYER_EYE = 0x1000, PLAYER_FORMULA = 0x2000, PLAYER_SHIELD = 0x4000 };
enum { METER_FULL = 166, PICKUP_SFX = 0x3B };

#endif
