#include "upload_queue.h"
#include "palette_slots.h"
void texture_release(int id);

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
