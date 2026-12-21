#include "resource_calls.h"
typedef unsigned int u32;
typedef unsigned char byte;
#include "upload_queue.h"
extern u32 resource_floor, texture_mode;
#include "texture_table.h"

void init_texture_8bpp(int source, int width, short height, short slot)
{
    Texture *t = &textures[slot];
    /* Store width as a halfword in the record. A zero low byte
     * denotes a 256-pixel row for storage and uploads. */
    if (!(t->draw_w = width & 0xFF)) t->draw_w = 0x100;
    t->draw_h = height;
    t->height = height;
    t->slot.busy = 1;
    t->width = width;
    t->flags = (texture_mode << 5) | TEXTURE_8BPP;
    texture_ptr[slot] = resource_floor;
    resource_floor = (resource_floor + t->draw_w * height + 7) & ~7;
    if (source) {
        queue_image_upload(UPLOAD_TEXTURE, (byte *)source, slot, t->draw_w, t->draw_h);
        drain_image_uploads(1);
    }
}

void install_texture_8bpp(int source, int width, short height, short slot, int low, int mid, int high)
{
    init_texture_8bpp(source, (short)width, height, slot);
    textures[slot].slot.storage = TEXTURE_FIXED_8BPP;
}
