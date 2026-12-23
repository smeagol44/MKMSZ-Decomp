#include "pad_accessory.h"
#include "save_buffer.h"
#include "action_calls.h"
extern void draw_ui_texture(byte *, int, int, int, int);
extern void glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern byte field_800B20B4[], field_800B15B0[], field_800AEF2C[], field_800AEF48[];
extern byte field_800AEC94[], field_800AECA8[];
extern int pad_check_card_flag_clear(void), save_find_free_slot(void);
extern int save_show_status(int, Controller *);

int save_prepare_slot(Controller *c)
{
    int status;
    int remaining;
    c->records = (struct Pickup *)-1;
    status = pad_check_card_flag_clear();
    if (!status) status = pad_probe_accessory();
    remaining = 2;
    if (status == 1) {
        remaining = 149;
        do {
            draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
            draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
            glyph_draw_aligned_text(field_800AEF2C, 160, 75, -1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AEF48, 160, 90, -1, field_800B15B0, 0x3DF, 1);
            controller_wait(1);
            remaining--;
        } while (remaining != -1);
        return 3;
    }
    do {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AEC94, 160, 75, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AECA8, 160, 90, 1, field_800B15B0, 0x3DF, 1);
        controller_wait(1);
        remaining--;
    } while (remaining != -1);
    status = save_read_buffer(&field_800B9BE0);
    if (!status) {
        if (save_find_free_slot() >= 0) return 2;
        return 1;
    }
    save_show_status(status, c);
    return 3;
}
