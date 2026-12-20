#include "sprite.h"

extern int func_8001C528(byte *, int, int);

void func_80073CEC(byte *a0, int a1, int x, int y, int flags)
{
    Sprite p;
    int v;

    v = func_8001C528(a0 + 4, 0x100, 0);
    p.color[3][2] = 0xFF;
    p.color[2][2] = 0xFF;
    p.color[1][2] = 0xFF;
    p.color[0][2] = 0xFF;
    p.color[3][1] = 0xFF;
    p.color[2][1] = 0xFF;
    p.color[1][1] = 0xFF;
    p.color[0][1] = 0xFF;
    p.color[3][0] = 0xFF;
    p.color[2][0] = 0xFF;
    p.color[1][0] = 0xFF;
    p.color[0][0] = 0xFF;
    p.texture = a1;
    p.palette = v - 0x80;
    p.flags = 0;
    if (flags & 1)
        p.flags = 0x10;
    if (flags & 2)
        p.flags |= 0x20;
    p.pos[0][0] = x;
    p.pos[0][1] = y;
    p.combine = 1;
    p.key = 2;
    p.alpha = 0xFF;
    p.mode = 0x0C087008;
    draw_sprite_rect_bands(&p);
}
