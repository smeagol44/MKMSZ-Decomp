#include "texture_table.h"
#include "resource_calls.h"
#include "upload_queue.h"
void install_texture_8bpp(int source, int width, short height, short slot, int low, int mid, int high)
{
    init_texture_8bpp(source, (short)width, height, slot);
    textures[slot].slot.storage = TEXTURE_FIXED_8BPP;
}
