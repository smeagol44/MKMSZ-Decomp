#include "sprite.h"


void story_draw_picture(int a0, int a1, short x, short y, u16 e, byte f, int g) {
    Sprite p;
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
    p.texture = a0;
    p.palette = a1;
    p.flags = 0;
    p.actor_flags = 0;
    p.pos[0][0] = x;
    p.pos[0][1] = y;
    p.combine = 1;
    p.key = e;
    p.alpha = f;
    p.mode = g;
    draw_sprite_rect_bands(&p);
}
