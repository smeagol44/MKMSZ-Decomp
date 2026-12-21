#include "actors.h"

#include "upload_queue.h"
extern void suppress_older_uploads(void);
extern void copy_aligned_or_bytes(byte *dst, byte *src, u32 count);

#define CURRENT upload_queue[upload_index]

void drain_image_uploads(int single)
{
    int x, y;
    byte *src, *dst;
    short *colors;
    u16 *palette;

    /* Drain in reverse order. Single-upload callers skip suppression. */
    while (upload_index >= 0) {
        if (!single)
            suppress_older_uploads();
        switch (CURRENT.kind) {
        case UPLOAD_TEXTURE:
            src = CURRENT.source;
            dst = (byte *)texture_ptr[CURRENT.slot];
            if ((textures[CURRENT.slot].flags & TEXTURE_FORMAT_MASK) == TEXTURE_8BPP) {
                copy_aligned_or_bytes(dst, src, (u32)CURRENT.count * CURRENT.height);
            } else {
                for (y = 0; y < CURRENT.height; ++y)
                    for (x = 0; x < CURRENT.count / 2; ++x) {
                        /* Swap the two 4-bit pixels in each byte. */
                        byte c = *src;
                        *dst++ = (c << 4) | ((c & 0xf0) >> 4);
                        src++;
                    }
            }
            break;
        case UPLOAD_PALETTE:
            /* Reverse the 5-bit color groups into RGBA5551. Preserve the
             * source reload after the store for the alpha decision. */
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
        case UPLOAD_SUPERSEDED:
            /* Already superseded by a later write to the same destination. */
            break;
        }
        --upload_index;
        if (single)
            break;
    }
}
