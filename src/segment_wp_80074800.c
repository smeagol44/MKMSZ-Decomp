#include "inventory_panel.h"

extern byte *field_80291C10;

void draw_inventory_mana_bar(int mana, int x, int y)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int w;
    byte *base;
    int x0, y0, x1, y1;

    base = field_80291C10;
    w = ((*(short *)(base + *(int *)(base + *(int *)(base + *(int *)(base + 0xFD8))) + 4) - 4) * ((mana << 8) / METER_FULL)) >> 8;
    if (w == 0) return;
    z = field_800BF304;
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
