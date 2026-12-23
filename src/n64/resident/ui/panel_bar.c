#include "inventory_panel.h"

extern byte *player_package;

void draw_inventory_health_bar(int health, int x, int y)
{
    byte color[4][4];
    DrawNode *p;
    int z, width, ratio, h;
    int x0, y0, y1;
    byte *base = player_package;
    byte red, cyan;

    h = *(short *)(base + *(int *)(base + *(int *)(base + *(int *)(base + 0xFA8))) + 4);
    /* Keep these expressions on one line for the original multiply scheduling. */
    ratio = ((health << 8) / METER_FULL) * 10; width = (int)((u32)h * ratio) >> 8;
    if (width == 0)
        return;
    z = view_focal_length;
    p = (DrawNode *)draw_peek_node();
    p->kind = DRAW_UNTEXTURED_QUAD;
    p->tiles = 0;
    p->mode = 0x404240;
    p->combine = 2;
    color[0][0] = color[0][1] = color[0][2] =
        color[1][0] = color[1][1] = color[1][2] = 0;
    red = (int)(((u32)(METER_FULL - health) << 8) * 255) / METER_FULL >> 8;
    cyan = (int)(((u32)health << 8) * 200) / METER_FULL >> 8;
    color[2][0] = color[3][0] = red;
    color[2][1] = color[3][1] = color[2][2] = color[3][2] = cyan;
    x0 = x - 160;
    y0 = y - 125;
    y1 = y - 119;
    PANEL_VERTEX(p, 0, x0, y0, z, color, 0x80);
    PANEL_VERTEX(p, 1, x0 + width, y0, z, color, 0x80);
    PANEL_VERTEX(p, 2, x0 + width, y1, z, color, 0x80);
    PANEL_VERTEX(p, 3, x0, y1, z, color, 0x80);
    draw_submit_by_texture(0);

    p = (DrawNode *)draw_peek_node();
    p->kind = DRAW_UNTEXTURED_QUAD;
    p->tiles = 0;
    p->mode = 0x404240;
    p->combine = 2;
    color[0][0] = color[1][0] = red;
    color[0][1] = color[1][1] = color[0][2] = color[1][2] = cyan;
    color[2][0] = color[2][1] = color[2][2] =
        color[3][0] = color[3][1] = color[3][2] = 0;
    y0 = y - 120;
    y1 = y - 114;
    PANEL_VERTEX(p, 0, x0, y0, z, color, 0x80);
    PANEL_VERTEX(p, 1, x0 + width, y0, z, color, 0x80);
    PANEL_VERTEX(p, 2, x0 + width, y1, z, color, 0x80);
    PANEL_VERTEX(p, 3, x0, y1, z, color, 0x80);
    draw_submit_by_texture(0);
}
