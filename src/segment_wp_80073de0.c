#include "sprite.h"

void func_80073DE0(int a0, int a1, int a2, int x, int y)
{
    Sprite p;
    p.color[3][2] = 0x80;
    p.color[2][2] = 0x80;
    p.color[1][2] = 0x80;
    p.color[0][2] = 0x80;
    p.color[3][1] = 0x80;
    p.color[2][1] = 0x80;
    p.color[1][1] = 0x80;
    p.color[0][1] = 0x80;
    p.color[3][0] = 0x80;
    p.color[2][0] = 0x80;
    p.color[1][0] = 0x80;
    p.color[0][0] = 0x80;
    p.texture = a1;
    p.palette = a0 - 0x80;
    p.flags = 0;
    p.pos[0][0] = x;
    p.pos[0][1] = y;
    p.combine = 1;
    p.key = 2;
    p.alpha = 0xFF;
    p.mode = 0x0C087008;
    draw_sprite_rect_bands(&p);
}
