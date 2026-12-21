#include "actors.h"
#include "texture_table.h"
#include "resource_calls.h"

extern int display_wait_for_swap_idle(int unused);
extern short g_stage_selector;
extern int palette_mode;
extern int stage_id;
extern u32 texture_mode;
extern int field_801114A4;
extern int field_802E82A8;

void load_image_package(byte *table)
{
    volatile int i;
    register short *cursor __asm__("$16");
    short *palette;
    int *image_count, *palette_count, *slot_count;
    TextureHeader *image;
    u32 saved_texture_mode = texture_mode;
    int width;
    register int size __asm__("$3");
    int low, middle, high;

    if (stage_id == 5)
        texture_mode = 0;
    else if (stage_id != 2)
        texture_mode = 2;
    /* A nonpositive image count would leave the incoming s0 in use.
     * All fifteen stock inputs overwrite it before the first read. */
    __asm__("" : "=r"(cursor));
    palette_mode = 1;
    field_801114A4 = 0;
    field_802E82A8 = 0;
    image_count = (int *)table;
    palette_count = image_count + 1;
    image = (TextureHeader *)(table + 8);
    for (i = 0; i < *image_count; i++) {
        u32 flags;
        u16 id;
        register u32 mid __asm__("$3");
        u32 top;

        flags = image->flags;
        cursor = (short *)(image + 1);
        width = image->width;
        low = flags & 0x3FF;
        __asm__("" : : "r"(low));
        mid = flags >> 10;
        top = flags >> 20;
        flags &= 0x80000000;
        id = image->slot;
        middle = mid & 0x3FF;
        high = top & 0xFF;
        if ((u32)(id - 0x200) < 0xBC)
            field_801114A4 = (short)id;
        if (flags) {
            install_texture_4bpp((int)cursor, width, image->height, image->slot, low, middle, high);
            width &= 0xFF;
            if (!width)
                width = 256;
            width >>= 1;
            size = width * image->height;
            cursor += size >> 1;
            size &= 1;
        } else {
            install_texture_8bpp((int)cursor, width, image->height, image->slot, low, middle, high);
            width &= 0xFF;
            if (!width)
                width = 256;
            size = width * image->height;
            cursor += size >> 1;
            size &= 3;
        }
        /* The two formats really use different remainder masks. */
        if (size)
            cursor++;
        /* Preserve the repeated alignment tests and cursor copies. */
        image = (TextureHeader *)cursor;
        if ((u32)cursor & 3) {
            cursor++;
            image = (TextureHeader *)cursor;
            if ((u32)cursor & 3) {
                cursor++;
                if ((u32)cursor & 3)
                    cursor++;
                image = (TextureHeader *)cursor;
            }
        }
    }
    if ((u32)cursor & 3)
        cursor++;
    palette = cursor;
    for (i = 0; i < *palette_count; i++) {
        cursor = palette + 2;
        palette_upload((byte *)cursor, palette[0], palette[1], 0);
        cursor += palette[0];
        palette = cursor;
    }
    /* The final count is followed by seven signed halfwords per slot. */
    slot_count = (int *)cursor;
    cursor = (short *)(slot_count + 1);
    if (stage_id == 2 && g_stage_selector == 6)
        texture_mode = 0;
    else
        texture_mode = saved_texture_mode;
    for (i = 0; i < *slot_count; i++) {
        int slot;
        register int slotWidth __asm__("$17");
        int slotHeight;
        register int extra __asm__("$7");
        slot = *cursor++;
        slotWidth = *cursor++;
        /* Only the second call site sign-extends this width again. */
        __asm__("" : "=r"(slotWidth) : "0"(slotWidth));
        slotHeight = *cursor++;
        extra = *cursor++;
        middle = *cursor++;
        high = *cursor++;
        if (*cursor++)
            reserve_texture_4bpp(slotWidth, slotHeight, slot, extra, middle, high);
        else
            reserve_texture_8bpp((short)slotWidth, slotHeight, slot, extra, middle, high);
    }
    display_wait_for_swap_idle(0);
    palette_mode = 0;
    texture_mode = saved_texture_mode;
}
