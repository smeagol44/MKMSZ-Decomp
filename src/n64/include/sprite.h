#ifndef MKMSZ_SPRITE_H
#define MKMSZ_SPRITE_H

#include "actors.h"

typedef struct {
    short pos[4][4];
    byte color[4][4];
    int texture, palette;
    u16 flags, actor_flags;
    short field3C, key, crop_width;
    byte alpha, field43;
    int mode, combine, field4C;
} Sprite;

typedef char check_sprite[sizeof(Sprite) == 0x50 ? 1 : -1];

void draw_project_sprite_bands(Sprite *p);
void draw_sprite_rect_bands(Sprite *p);

#endif
