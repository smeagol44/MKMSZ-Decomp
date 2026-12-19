#include "texture_table.h"
typedef unsigned int u32;
typedef unsigned char byte;
typedef struct { short storage, busy; } TextureSlot;
typedef struct {
    short flags, field2, width, height, draw_w, draw_h;
    TextureSlot slot;
} Texture;
extern Texture textures[];
extern void func_8001C110(int, short, short, short);
void func_8001C1FC(int kind, int a, short b, short slot, int low, int mid, int high)
{
    func_8001C110(kind, a, b, slot);
    textures[slot].slot.storage = 1;
}
