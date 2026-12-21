typedef unsigned int u32;
typedef unsigned char byte;
#include "upload_queue.h"
extern u32 resource_floor, texture_mode;
#include "texture_table.h"
extern void init_texture_4bpp(int, short, short, short);

void init_texture_4bpp(int source, short width, short height, short slot)
{
    Texture *t = &textures[slot];
    /* Store width as a halfword in the record. A zero low byte
     * denotes a 256-pixel row for storage and uploads. */
    if (!(t->draw_w = width & 0xFF)) t->draw_w = 0x100;
    t->draw_h = height;
    t->slot.busy = 1;
    t->width = width;
    t->height = height;
    t->flags = (texture_mode << 5);
    texture_ptr[slot] = resource_floor;
    resource_floor = (resource_floor + (t->draw_w >> 1) * height + 7) & ~7;
    if (source) {
        queue_image_upload(UPLOAD_TEXTURE, (byte *)source, slot, t->draw_w, t->draw_h);
        drain_image_uploads(1);
    }
}

void install_texture_4bpp(int source, int width, short height, short slot, int low, int mid, int high)
{
    init_texture_4bpp(source, width, height, slot);
    textures[slot].slot.storage = TEXTURE_FIXED_4BPP;
}
