#include "inventory_panel.h"

void draw_inventory_row_green(int visible_row)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int y0, y1, x;

    z = field_800BF304;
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
