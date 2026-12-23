#include "inventory.h"
#include "actors.h"
#include "inventory_panel.h"

void draw_ui_text(byte *text, int x, int y, int spacing, byte *sheet);
extern byte *field_800A633C[];
extern byte field_800B1E20[];
int text_width(signed char *text, int spacing);
extern byte D_800B1E44[];
extern byte **field_800A6A74[];
extern byte **field_800A6CA0[];
extern byte *player_package;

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

void draw_inventory_row_blue(int visible_row)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int y0, y1, x;

    z = view_focal_length;
    p = (DrawNode *)draw_peek_node();
    p->kind = DRAW_UNTEXTURED_QUAD;
    p->combine = 2;
    p->tiles = 0;
    p->mode = 0x404240;
    color[0][0] = color[0][1] = color[1][0] = color[1][1] = color[2][0] = color[2][1] = color[3][0] = color[3][1] = 0;
    color[0][2] = color[1][2] = color[2][2] = color[3][2] = 0x80;
    y0 = visible_row * 11 - 0x4D;
    y1 = visible_row * 11 - 0x43;
    x = -0x50;
    PANEL_VERTEX(p, 0, x - 0x40, y0, z, color, 0x80);
    PANEL_VERTEX(p, 1, x, y0, z, color, 0x80);
    PANEL_VERTEX(p, 2, x, y1, z, color, 0x80);
    PANEL_VERTEX(p, 3, -0x90, y1, z, color, 0x80);
    draw_submit_by_texture(0);
}

void draw_inventory_row_green(int visible_row)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int y0, y1, x;

    z = view_focal_length;
    p = (DrawNode *)draw_peek_node();
    p->kind = DRAW_UNTEXTURED_QUAD;
    p->combine = 2;
    p->tiles = 0;
    p->mode = 0x404240;
    color[0][0] = color[0][2] = color[1][0] = color[1][2] = color[2][0] = color[2][2] = color[3][0] = color[3][2] = 0;
    color[0][1] = color[1][1] = color[2][1] = color[3][1] = 0x80;
    y0 = visible_row * 11 - 0x4D;
    y1 = visible_row * 11 - 0x43;
    x = -0x50;
    PANEL_VERTEX(p, 0, x - 0x40, y0, z, color, 0x80);
    PANEL_VERTEX(p, 1, x, y0, z, color, 0x80);
    PANEL_VERTEX(p, 2, x, y1, z, color, 0x80);
    PANEL_VERTEX(p, 3, -0x90, y1, z, color, 0x80);
    draw_submit_by_texture(0);
}

void draw_power_selection(int power_index)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int x0, x1;

    z = view_focal_length;
    p = (DrawNode *)draw_peek_node();
    p->kind = DRAW_UNTEXTURED_QUAD;
    p->tiles = 0;
    p->combine = 2;
    p->mode = 0x404240;
    color[0][0] = color[0][1] = color[1][0] = color[1][1] = color[2][0] = color[2][1] = color[3][0] = color[3][1] = 0;
    color[0][2] = color[1][2] = color[2][2] = color[3][2] = 0x80;
    x0 = (power_index << 5) - 0x2A;
    x1 = (power_index << 5) - 0xA;
    PANEL_VERTEX(p, 0, x0, 0x47, z, color, 0x80);
    PANEL_VERTEX(p, 1, x1, 0x47, z, color, 0x80);
    PANEL_VERTEX(p, 2, x1, 0x6B, z, color, 0x80);
    PANEL_VERTEX(p, 3, x0, 0x6B, z, color, 0x80);
    draw_submit_by_texture(0);
}

void draw_inventory_mana_bar(int mana, int x, int y)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int w;
    byte *base;
    int x0, y0, x1, y1;

    base = player_package;
    w = ((*(short *)(base + *(int *)(base + *(int *)(base + *(int *)(base + 0xFD8))) + 4) - 4) * ((mana << 8) / METER_FULL)) >> 8;
    if (w == 0) return;
    z = view_focal_length;
    p = (DrawNode *)draw_peek_node();
    p->kind = DRAW_UNTEXTURED_QUAD;
    p->combine = 2;
    p->tiles = 0;
    p->mode = 0x404240;
    color[0][0] = color[3][0] = 0;
    color[1][0] = color[2][0] = 0xFF;
    color[0][1] = color[3][1] = 0;
    color[0][2] = color[1][2] = color[2][2] = color[3][2] = color[1][1] = color[2][1] = 0xFF;
    x0 = x - 0xA0;
    y0 = y - 0x7B;
    x1 = x0 + w;
    y1 = y - 0x78;
    PANEL_VERTEX(p, 0, x0, y0, z, color, 0x80);
    PANEL_VERTEX(p, 1, x1, y0, z, color, 0x80);
    PANEL_VERTEX(p, 2, x1, y1, z, color, 0x80);
    PANEL_VERTEX(p, 3, x0, y1, z, color, 0x80);
    draw_submit_by_texture(0);
}
