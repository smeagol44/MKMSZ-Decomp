#include "actors.h"
extern void draw_ui_texture(byte *, int, int, int, int);
extern void controller_wait(int ticks);
extern u16 field_800A5FA0;
extern int field_800A5FD4[];
extern byte field_800B2090[];

void draw_item_status_loop(void) {
    int bit;
    int icon_x;
    int icon_y = 40;
    for (;;) {
        icon_x = 20;
        for (bit = 0; bit < 8; bit++) {
            if (((short)field_800A5FA0 >> bit) & 1) {
                draw_ui_texture(field_800B2090, field_800A5FD4[bit], icon_x, icon_y, 0);
                icon_x += 30;
            }
        }
        controller_wait(1);
    }
}
