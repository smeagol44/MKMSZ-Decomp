#include "actors.h"
extern int pad_query_first_port_ok(void);
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern void draw_ui_texture(byte *, int, int, int, int);
extern void controller_wait(int ticks);
extern byte field_800B15B0[];
extern byte field_800B20B4[];
extern byte field_800AF25C[];
extern byte field_800AF274[];
extern byte field_800AF28C[];

void frontend_show_no_controller(void)
{
    if (pad_query_first_port_ok() == 0) {
        for (;;) {
            draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
            draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
            glyph_draw_aligned_text(field_800AF25C, 160, 75, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AF274, 160, 90, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AF28C, 160, 105, 1, field_800B15B0, 0x3DF, 1);
            controller_wait(1);
        }
    }
    controller_wait(3);
}
