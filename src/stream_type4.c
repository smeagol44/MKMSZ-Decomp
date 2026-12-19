#include "actors.h"
extern byte field_802E7E20[1024];

void func_80003428(byte *src, byte **out)
{
    int write = 1;
    int mask = 0x3ff;
    u32 bit = 0x80;
    byte *dst = *out;
    byte *data = src + 4;
    register byte *flags __asm__("$11");
    byte group;

    /* Keep the two stream bases materialized before the byte loads.
     * Both ties pass initialized pointers through unchanged. */
    __asm__("" : "=r"(data) : "0"(data));
    flags = data + 4;
    __asm__("" : "=r"(flags) : "0"(flags));
    group = *flags++;
    data += data[0] + (data[1] << 8) + (data[2] << 16) + ((u32)data[3] << 24);

    for (;;) {
        if (group & bit) {
            byte value = *data++;
            field_802E7E20[write] = value;
            *dst++ = value;
            write = (write + 1) & mask;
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
                byte value = field_802E7E20[(offset + i) & mask];
                *dst++ = value;
                field_802E7E20[write] = value;
                write = (write + 1) & mask;
            }
        }
        bit >>= 1;
        if (bit == 0) {
            bit = 0x80;
            group = *flags++;
        }
    }
    *out = dst;
}
