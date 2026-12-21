#include "inventory.h"
#include "actors.h"
void draw_ui_text(byte *text, int x, int y, int spacing, byte *sheet);
extern byte *field_800A633C[];
extern byte field_800B1E20[];

void draw_inventory_names(void)
{
    int x = 0x11;
    int y = 0x2D;
    int count = 0;
    int i;
    for (i = 0; i < INVENTORY_SLOTS; i++) {
        if (g_live_inventory[i] != INVENTORY_EMPTY) {
            draw_ui_text(field_800A633C[g_live_inventory[i]], x, y, 2, field_800B1E20);
            y += 0xB;
            count++;
        }
        if (count >= INVENTORY_SLOTS)
            break;
    }
}
