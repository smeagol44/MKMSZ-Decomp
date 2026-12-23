/* Image arena and texture slots. */
#include "upload_queue.h"
#include "palette_slots.h"

typedef unsigned int u32;
typedef unsigned char byte;
extern u32 texture_top;
extern u32 resource_floor;
extern byte D_8034B000[];
extern byte D_80400000[];
void texture_release(int id);
extern unsigned int texture_mode;
void reset_image_arena(void);

void release_transient_image_slots(void)
{
    int i;
    for (i = TEXTURE_POOL_FIRST; i < TEXTURE_POOL_END; i++) {
        if (textures[i].slot.storage != TEXTURE_FIXED_4BPP &&
            textures[i].slot.storage != TEXTURE_FIXED_8BPP)
            texture_release(i);
    }
    for (i = 0; i < PALETTE_SELECTOR_COUNT; i++) {
        if (field_80290A00[i].size != PALETTE_PRESERVED)
            field_80290A00[i].active = PALETTE_FREE;
        if (palette_sizes[i] != PALETTE_PRESERVED)
            palette_sizes[i] = 0;
    }
}

void reset_image_slots(void)
{
    int i;
    reset_image_arena();
    for (i = 0; i < 0x48C; i++) {
        textures[i].flags = -1;
        textures[i].slot.busy = 0;
        textures[i].slot.storage = TEXTURE_STACK;
    }
    for (i = 0; i < PALETTE_SELECTOR_COUNT; i++) {
        field_80290A00[i].active = PALETTE_FREE;
        palette_sizes[i] = 0;
        field_802E73E0[i] = 0;
    }
    texture_mode = 1;
}

/* Fixed images and palettes grow upward. Stack textures grow down
 * from the exclusive end of the 4 MiB memory range. */
void reset_image_arena(void)
{
    resource_floor = (u32)D_8034B000;
    texture_top = (u32)D_80400000;
}

void suppress_older_uploads(void)
{
    u32 current;
    u32 addr;
    int i;

    switch (upload_queue[upload_index].kind) {
    case UPLOAD_TEXTURE:
        current = texture_ptr[upload_queue[upload_index].slot];
        break;
    case UPLOAD_PALETTE:
        current = field_802E73E0[upload_queue[upload_index].slot];
        break;
    case UPLOAD_SUPERSEDED:
        return;
    }
    /* Compare destination addresses, even across different upload kinds. */
    for (i = 0; i < upload_index; i++) {
        switch (upload_queue[i].kind) {
        case UPLOAD_TEXTURE:
            addr = texture_ptr[upload_queue[i].slot];
            break;
        case UPLOAD_PALETTE:
            addr = field_802E73E0[upload_queue[i].slot];
            break;
        case UPLOAD_SUPERSEDED:
            addr = 0;
            break;
        }
        if (addr == current)
            upload_queue[i].kind = UPLOAD_SUPERSEDED;
    }
}
