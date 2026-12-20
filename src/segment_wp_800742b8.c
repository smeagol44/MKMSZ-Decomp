#include "inventory.h"
#include "actors.h"
void draw_ui_text(byte *text, int x, int y, int spacing, byte *sheet);
int text_width(signed char *text, int spacing);
extern byte D_800B1E44[];
extern byte **field_800A6A74[];
extern byte **field_800A6CA0[];
void draw_inventory_description(int selection, int power_page)
{
    byte **list;
    int i = 0;
    int y = 0x15;
    int x = 0xEB;
    /* Item selection is a physical slot. Power selection is a direct index. */
    if (power_page == 0)
        list = field_800A6A74[g_live_inventory[selection]];
    else
        list = field_800A6CA0[selection];
    do {
        if (list[i] == (byte *)1) {
            y += 4;
            i++;
        }
        draw_ui_text(list[i], x - text_width((signed char *)list[i], 2) / 2, y, 2, D_800B1E44);
        i++;
        y += 0xB;
    } while (list[i]);
}
