#include "actors.h"
extern byte field_802E7E20[1024];

void embedded_image_type4_decode(byte *src, byte **output_cursor)
{
    /* Slot zero is reserved as the end token when read as an offset.
     * Copy through the ring byte by byte so references can overlap. */
    int ring_cursor = 1;
    int ring_mask = 0x3ff;
    u32 bit = 0x80;
    byte *dst = *output_cursor;
    byte *data = src + 4;
    register byte *flags __asm__("$11");
    byte controls;

    /* Keep the two stream bases materialized before the byte loads.
     * Both ties pass initialized pointers through unchanged. */
    __asm__("" : "=r"(data) : "0"(data));
    flags = data + 4;
    __asm__("" : "=r"(flags) : "0"(flags));
    controls = *flags++;
    data += data[0] + (data[1] << 8) + (data[2] << 16) + ((u32)data[3] << 24);

    for (;;) {
        if (controls & bit) {
            byte value = *data++;
            field_802E7E20[ring_cursor] = value;
            *dst++ = value;
            ring_cursor = (ring_cursor + 1) & ring_mask;
        } else {
            int offset = *data++;
            int length = *data++;
            int i;
            offset <<= 2;
            offset |= (u32)length >> 6;
            length &= 0x3F;
            if (!offset) break;
            /* The encoded low six bits represent count minus two. */
            length++;
            for (i = 0; i <= length; i++) {
                byte value = field_802E7E20[(offset + i) & ring_mask];
                *dst++ = value;
                field_802E7E20[ring_cursor] = value;
                ring_cursor = (ring_cursor + 1) & ring_mask;
            }
        }
        bit >>= 1;
        if (bit == 0) {
            bit = 0x80;
            controls = *flags++;
        }
    }
    *output_cursor = dst;
}
