#include "inventory_panel.h"
#include "glyph_text.h"

extern unsigned int lives;
extern void presentation_setup(int x, int y, int arg);
extern void text_draw_repeated_digit_aligned(int, int, int, byte *);
extern void draw_ui_texture(byte *, int, int, int, int);
extern void draw_ui_texture_with_handle(int, int, int, int, int);
extern void draw_ui_text(byte *, int, int, int, byte *);
extern void draw_inventory_names(void);
extern void draw_inventory_description(int, int);
extern void draw_inventory_mana_bar(int, int, int);
extern void draw_inventory_health_bar(int, int, int);
extern void draw_experience_totals(void);
extern byte field_800B15B0[], field_800B1D80[], field_800B1DC4[], field_800B1E20[];
extern byte field_800AE914[], field_800AE918[], field_800AE91C[], field_800AE920[];
extern byte field_800AE928[], field_800AE92C[], field_800AE938[];
extern byte *field_800A60F0[];
extern int field_800A61AC[];
extern short field_800BF30A, inventory_scroll;
extern unsigned short width_space, width_comma, width_dash, width_dot, width_apostrophe, width_question;

extern int evaluate_power_tier(int);
extern int field_800C1248, field_802C1BA4;
extern int field_800A5FB0[];
extern byte field_800B1B28[];

/* Called by the native menu at 80073B80. The selection is either a
 * physical item slot or an index into the separate power description list. */
void draw_inventory_panel(int item_slot, int power_index, int power_page)
{
    int shown;
    int item;

    presentation_setup(0x14, 0x15, 1);
    shown = lives;
    if (shown >= 10) {
        shown = 9;
    }
    text_draw_repeated_digit_aligned(shown, 1, 0x35C, field_800B15B0);
    draw_ui_texture_with_handle(0x90, 0x15, 0x13, 0xE, 0x13);
    draw_ui_texture_with_handle(0x90, 0x16, 0x14, 0x2E, 0x1C);
    draw_inventory_mana_bar(g_player_controller->mana, 0x30, 0x20);
    draw_inventory_health_bar(g_player_controller->health, 0x2F, 0x16);
    draw_ui_texture_with_handle(0x90, 0x12, 9, 0x2D, 0x13);
    draw_ui_texture_with_handle(0x90, 0x13, 0xA, 0x39, 0x13);
    draw_ui_texture_with_handle(0x90, 0x13, 0xA, 0x43, 0x13);
    draw_ui_texture_with_handle(0x90, 0x13, 0xA, 0x4D, 0x13);
    draw_ui_texture_with_handle(0x90, 0x13, 0xA, 0x57, 0x13);
    draw_ui_texture_with_handle(0x90, 0x13, 0xA, 0x61, 0x13);
    draw_ui_texture_with_handle(0x90, 0x13, 0xA, 0x6B, 0x13);
    draw_ui_texture_with_handle(0x90, 0x13, 0xA, 0x75, 0x13);
    draw_ui_texture_with_handle(0x90, 0x13, 0xA, 0x7F, 0x13);
    draw_ui_texture_with_handle(0x90, 0x14, 0xB, 0x89, 0x13);
    draw_ui_texture(field_800B1D80, 0x3B6, 0xD, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B6, 0x2D, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B6, 0x4D, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B8, 0xD, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0xD, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0x2D, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0x4D, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B8, 0x6D, 0xA0, 0);
    draw_ui_text(field_800AE914, 0x14, 0xA9, 2, field_800B1E20);
    draw_ui_text(field_800AE918, 0x14, 0xBE, 2, field_800B1E20);
    draw_ui_text(field_800AE91C, 0x14, 0xD3, 2, field_800B1E20);
    draw_ui_text(field_800AE920, 0x22, 0xA9, 2, field_800B1E20);
    draw_ui_text(field_800AE928, 0x22, 0xBE, 2, field_800B1E20);
    if (power_page == 0) {
        draw_ui_text(field_800AE92C, 0x22, 0xD3, 2, field_800B1E20);
    } else {
        draw_ui_text(field_800AE938, 0x22, 0xD3, 2, field_800B1E20);
    }
    draw_ui_texture(field_800B1D80, 0x3C2, 0xE, 0xA2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0xE, 0xC2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0x2E, 0xA2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0x2E, 0xC2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0x4E, 0xA2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0x4E, 0xC2, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x35, 0xA5, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x136, 0xA5, 0);
    draw_experience_totals();
    draw_ui_texture(field_800B1D80, 0x3B6, 0x75, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B6, 0x95, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B6, 0xB5, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B6, 0xD5, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B6, 0xF5, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B6, 0x115, 0xE3, 0);
    draw_ui_texture(field_800B1D80, 0x3B8, 0x75, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0x75, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0x95, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0xB5, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0xD5, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0xF5, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B7, 0x115, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3B8, 0x135, 0xA0, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0x76 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0x96 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0xB6 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0xD6 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0xF6 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0x116 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0x136 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0x156 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C7, 0x176 - inventory_scroll, 0xB8, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0x76, 0xA2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0x96, 0xA2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0xB6, 0xA2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0xD6, 0xA2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0xF6, 0xA2, 0);
    draw_ui_texture(field_800B1D80, 0x3C2, 0x116, 0xA2, 0);
    if (inventory_item_count() > 0) {
        draw_inventory_names();
    }
    draw_ui_texture(field_800B1D80, 0x3BA, 0xC, 0x26, 1);
    draw_ui_texture(field_800B1D80, 0x3BA, 0x30, 0x26, 0);
    draw_ui_texture(field_800B1D80, 0x3BC, 0x54, 0x56, 0);
    if ((field_800BF30A == 0) && (inventory_item_count() > 0)) {
        item = g_live_inventory[item_slot];
        draw_ui_texture(field_800A60F0[item], field_800A61AC[item], 0x6D, 0x49, 0);
    }
    draw_ui_texture(field_800B1D80, 0x3BB, 0x6B, 0x48, 0);
    draw_ui_texture(field_800B1D80, 0x3BB, 0x7F, 0x48, 1);
    if (power_page == 0) {
        if (field_800BF30A == 0) {
            if (inventory_item_count() > 0) {
                draw_inventory_description(item_slot, 0);
            }
        } else {
            field_800BF30A--;
        }
    } else {
        draw_inventory_description(power_index, 1);
    }
    draw_ui_texture(field_800B1DC4, 0x3BD, 0xA8, 0x12, 0);
    draw_ui_texture(field_800B1DC4, 0x3BD, 0xE8, 0x12, 0);
    draw_ui_texture(field_800B1DC4, 0x3BD, 0xA8, 0x52, 0);
    draw_ui_texture(field_800B1DC4, 0x3BD, 0xE8, 0x52, 0);
    draw_ui_texture(field_800B1DC4, 0x3C0, 0x9E, 6, 2);
    draw_ui_texture(field_800B1DC4, 0x3BF, 0x9E, 0x12, 0);
    draw_ui_texture(field_800B1DC4, 0x3BE, 0x9E, 0x32, 0);
    draw_ui_texture(field_800B1DC4, 0x3BF, 0x9E, 0x52, 0);
    draw_ui_texture(field_800B1DC4, 0x3BF, 0x9E, 0x72, 0);
    draw_ui_texture(field_800B1DC4, 0x3C0, 0x9E, 0x92, 0);
    draw_ui_texture(field_800B1DC4, 0x410, 0xA8, 6, 0);
    draw_ui_texture(field_800B1DC4, 0x40F, 0xC8, 6, 0);
    draw_ui_texture(field_800B1DC4, 0x40F, 0xE8, 6, 0);
    draw_ui_texture(field_800B1DC4, 0x410, 0x108, 6, 0);
    draw_ui_texture(field_800B1DC4, 0x3C0, 0x128, 6, 3);
    draw_ui_texture(field_800B1DC4, 0x3BE, 0x128, 0x12, 1);
    draw_ui_texture(field_800B1DC4, 0x3BF, 0x128, 0x32, 1);
    draw_ui_texture(field_800B1DC4, 0x3BE, 0x128, 0x52, 1);
    draw_ui_texture(field_800B1DC4, 0x3BF, 0x128, 0x72, 1);
    draw_ui_texture(field_800B1DC4, 0x3C0, 0x128, 0x92, 1);
    draw_ui_texture(field_800B1DC4, 0x40F, 0xA8, 0x92, 2);
    draw_ui_texture(field_800B1DC4, 0x40F, 0xC8, 0x92, 2);
    draw_ui_texture(field_800B1DC4, 0x410, 0xE8, 0x92, 2);
    draw_ui_texture(field_800B1DC4, 0x410, 0x108, 0x92, 2);
    draw_ui_texture(field_800B1D80, 0x3C1, 0, 0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0, 0x40, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0, 0x80, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0, 0xC0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x40, 0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x40, 0x40, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x40, 0x80, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x40, 0xC0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x80, 0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x80, 0x40, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x80, 0x80, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x80, 0xC0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0xC0, 0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0xC0, 0x40, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0xC0, 0x80, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0xC0, 0xC0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x100, 0, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x100, 0x40, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x100, 0x80, 0);
    draw_ui_texture(field_800B1D80, 0x3C1, 0x100, 0xC0, 0);
}

/* Draws a NUL-terminated string with draw_ui_texture(sheet, glyph, x, y, 0),
   advancing x by the glyph width's high byte (signed) plus spacing. Space
   advances by width_space >> 8 only; ',' '-' '.' are drawn 6/3/6 lower;
   '\'' and '?' have their own glyphs; '0' is glyph 0x3F5, '1'..'9' are
   c + 0x3BB and other characters c + 0x391 (widths from glyphs[]). The
   same character map as text_width (src/n64/resident/render/text.c) except for the digits. */
void draw_ui_text(byte *text, int x, int y, int spacing, byte *sheet)
{
    int space = width_space >> 8;
    int c;
    int glyph;

    while ((c = *(signed char *)text++)) {
        if (c == ' ') {
            x += space;
        } else if (c == ',') {
            y += 6;
            draw_ui_texture(sheet, 0x3F6, x, y, 0);
            y -= 6;
            x += (signed char)(width_comma >> 8) + spacing;
        } else if (c == '-') {
            /* The do/while (0) (a macro body, perhaps) is required: GCC 2.7.2
               weights references inside it as loop references, which gives
               sheet s4 and text s5 as in the ROM. */
            do {
                y += 3;
                draw_ui_texture(sheet, 0x401, x, y, 0);
            } while (0);
            y -= 3;
            x += (signed char)(width_dash >> 8) + spacing;
        } else if (c == '.') {
            y += 6;
            draw_ui_texture(sheet, 0x3F7, x, y, 0);
            y -= 6;
            x += (signed char)(width_dot >> 8) + spacing;
        } else if (c == 39) {
            draw_ui_texture(sheet, 0x403, x, y, 0);
            x += (signed char)(width_apostrophe >> 8) + spacing;
        } else if (c == '?') {
            draw_ui_texture(sheet, 0x3F8, x, y, 0);
            x += (signed char)(width_question >> 8) + spacing;
        } else if (c == '0') {
            draw_ui_texture(sheet, 0x3F5, x, y, 0);
            x += (signed char)(glyphs[0x3F5].packed_width >> 8) + spacing;
        } else {
            if (c >= '0' && c <= '9') {
                glyph = c + 0x3BB;
            } else {
                glyph = c + 0x391;
            }
            draw_ui_texture(sheet, glyph, x, y, 0);
            x += (signed char)(glyphs[glyph].packed_width >> 8) + spacing;
        }
    }
}

/* Redraw the power strip after evaluating the stage-capped tier. The
 * scrolling offset applies both to the bar width and to the icon positions. */
void draw_power_strip(int xp, int x, int y)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int w;
    int x0, y0, x1, y1;
    int i;
    int offset;

    field_800C1248 = evaluate_power_tier(xp);
    if (field_800C1248 >= 10) {
        field_800C1248 = 9;
    }
    if (field_802C1BA4 != 0) {
        z = view_focal_length;
        p = (DrawNode *)draw_peek_node();
        p->kind = DRAW_UNTEXTURED_QUAD;
        p->combine = 2;
        p->tiles = 0;
        p->mode = 0x404240;
        color[2][0] = color[3][0] = 0x5A;
        color[2][1] = color[3][1] = 0xAA;
        color[0][0] = color[0][1] = color[0][2] = color[1][0] = color[1][1] = color[1][2] = 0;
        color[2][2] = color[3][2] = 0x82;
        x0 = x - 0xA0;
        y0 = y - 0x78;
        w = field_802C1BA4 - inventory_scroll;
        if (w >= 0xBF) {
            w = 0xBE;
        }
        x1 = x0 + w;
        y1 = y - 0x72;
        PANEL_VERTEX(p, 0, x0, y0, z, color, 0xC0);
        PANEL_VERTEX(p, 1, x1, y0, z, color, 0xC0);
        PANEL_VERTEX(p, 2, x1, y1, z, color, 0xC0);
        PANEL_VERTEX(p, 3, x0, y1, z, color, 0xC0);
        draw_submit_by_texture(0);
    }
    for (i = 0; i < field_800C1248; i++) {
        offset = inventory_scroll - 0x78;
        draw_ui_texture(field_800B1B28, field_800A5FB0[i], (i << 5) - offset, 0xC4, 0);
    }
}
