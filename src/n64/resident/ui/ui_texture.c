#include "sprite.h"

extern int palette_acquire(byte *, short, short);

void draw_ui_texture(byte *sheet, int texture, int x, int y, int flags)
{
    Sprite p;
    int handle;

    handle = palette_acquire(sheet + 4, 0x100, 0);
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
    p.texture = texture;
    p.palette = handle - 0x80;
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

/* The third argument is supplied by the menu but never read here. */
void draw_ui_texture_with_handle(int handle, int texture, int unused, int x, int y)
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
    p.texture = texture;
    p.palette = handle - 0x80;
    p.flags = 0;
    p.pos[0][0] = x;
    p.pos[0][1] = y;
    p.combine = 1;
    p.key = 2;
    p.alpha = 0xFF;
    p.mode = 0x0C087008;
    draw_sprite_rect_bands(&p);
}
