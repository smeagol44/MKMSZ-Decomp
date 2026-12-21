#include "texture_table.h"
typedef unsigned int u32;
typedef unsigned char byte;
#include "upload_queue.h"
extern void init_texture_4bpp(int, short, short, short);
void install_texture_4bpp(int source, int width, short height, short slot, int low, int mid, int high)
{
    init_texture_4bpp(source, width, height, slot);
    textures[slot].slot.storage = TEXTURE_FIXED_4BPP;
}
