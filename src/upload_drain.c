#include "actors.h"

#include "upload_queue.h"
extern void func_8001DA98(void);
extern void copy_aligned_or_bytes(byte *dst, byte *src, u32 count);

#define CURRENT upload_queue[upload_index]

void func_8001D7F0(int single)
{
    int x, y;
    byte *src, *dst;
    short *colors;
    u16 *palette;

    /* Drain in reverse order. Single-upload callers skip suppression. */
    while (upload_index >= 0) {
        if (!single)
            func_8001DA98();
        switch (CURRENT.kind) {
        case 1:
            src = CURRENT.source;
            dst = (byte *)texture_ptr[CURRENT.slot];
            if ((textures[CURRENT.slot].flags & 0x180) == 0x80) {
                copy_aligned_or_bytes(dst, src, (u32)CURRENT.count * CURRENT.field10);
            } else {
                for (y = 0; y < CURRENT.field10; ++y)
                    for (x = 0; x < CURRENT.count / 2; ++x) {
                        byte c = *src;
                        *dst++ = (c << 4) | ((c & 0xf0) >> 4);
                        src++;
                    }
            }
            break;
        case 2:
            /* Preserve the source reload after the palette store. */
            colors = (short *)CURRENT.source;
            palette = (u16 *)field_802E73E0[CURRENT.slot];
            for (x = 0; x < CURRENT.count; ++x) {
                u16 c = *colors;
                *palette = ((c << 11) & 0xF800) | ((c << 1) & 0x7C0) | ((c >> 9) & 0x3E);
                if (*colors)
                    *palette |= 1;
                colors++;
                palette++;
            }
            break;
        case 3:
            /* Already superseded by a later write to the same destination. */
            break;
        }
        --upload_index;
        if (single)
            break;
    }
}
