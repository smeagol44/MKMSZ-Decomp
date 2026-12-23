#include "pad_accessory.h"
#include "action_calls.h"

extern byte field_800AE9C0[], field_800AE9D4[], field_800AE9E4[], field_800AE9F8[];
extern byte field_800B15B0[], field_800B20B4[];
extern byte field_800AEFFC[], field_800AF004[], field_800AF00C[], field_800AF014[];
extern byte field_800AF01C[], field_800AF024[], field_800AF02C[], field_800AF034[];
extern volatile u16 field_800BF2EE[];
extern int stage_id;
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern void draw_ui_texture(byte *, int, int, int, int);

void save_show_password(Controller *self)
{
    int stage = stage_id;
    int previous = -1;
    byte *label;
    self->records = (struct Pickup *)-1;
    if (stage < 0)
        stage = -stage;
    switch (stage) {
    case 1: label = field_800AEFFC; break;
    case 3: label = field_800AF004; break;
    case 4: label = field_800AF00C; break;
    case 2: label = field_800AF014; break;
    case 5: label = field_800AF01C; break;
    case 8: label = field_800AF024; break;
    case 9: label = field_800AF02C; break;
    default: return;
    }
    for (;;) {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AF034, 160, 60, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(label, 160, 75, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9C0, 160, 100, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9D4, 160, 115, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9E4, 160, 130, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9F8, 160, 145, 1, field_800B15B0, 0x3DF, 1);
        if ((field_800BF2EE[0] & 2) && !(previous & 2)) {
            pad_probe_accessory();
            return;
        }
        previous = field_800BF2EE[0];
        controller_wait(1);
    }
}
