#include "inventory_panel.h"

void draw_power_selection(int power_index)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int x0, x1;

    z = field_800BF304;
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
