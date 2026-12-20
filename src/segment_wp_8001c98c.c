#include "upload_queue.h"
#include "palette_slots.h"
extern unsigned int texture_mode;
void reset_image_arena(void);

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
