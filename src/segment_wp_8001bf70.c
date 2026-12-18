#include "resource_calls.h"
typedef unsigned int u32;
typedef unsigned char byte;
typedef struct { short storage, busy; } TextureSlot;
typedef struct {
    short flags, field2, width, height, draw_w, draw_h;
    TextureSlot slot;
} Texture;
extern Texture textures[];
extern u32 texture_ptr[], resource_floor, texture_mode;
extern void func_8001D6EC(int, byte *, int, int, int);
extern void func_8001D7F0(int);

void func_8001BF70(int source, int width, short height, short slot)
{
    Texture *t = &textures[slot];
    if (!(t->draw_w = width & 0xFF)) t->draw_w = 0x100;
    t->draw_h = height;
    t->height = height;
    t->slot.busy = 1;
    t->width = width;
    t->flags = (texture_mode << 5) | 0x80;
    texture_ptr[slot] = resource_floor;
    resource_floor = (resource_floor + t->draw_w * height + 7) & ~7;
    if (source) {
        func_8001D6EC(1, (byte *)source, slot, t->draw_w, t->draw_h);
        func_8001D7F0(1);
    }
}
