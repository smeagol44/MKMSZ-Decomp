#include "fighter_image.h"

extern byte *field_800EEB8C;
extern void decode_image_type2(byte *, byte **);
extern void embedded_image_type4_decode(byte *, byte **);

int embedded_image_decode_dispatch(byte *src)
{
    byte *out;
    register byte *tmp __asm__("$2");
    register u32 start __asm__("$17");
    u16 tag;

    /* Unsupported tags return the incoming s1 bits. Do not infer a
     * pointer or install a default buffer on that path. */
    __asm__("" : "=r"(start));
    if (*(u32 *)src == 0x05000000) tag = 5;
    else tag = (byte)(src[3] & 0x3F);
    switch (tag) {
    case 0:
        start = (u32)(src + 4);
        break;
    case 2:
        tmp = field_800EEB8C;
        start = (u32)(out = tmp);
        decode_image_type2(src, &out);
        goto align;
    /* These tags only align the current cursor. */
    case 1:
    case 3:
        tmp = field_800EEB8C;
        start = (u32)(out = tmp);
        field_800EEB8C = (byte *)(((u32)out + 3) & ~3);
        __asm__("" : : : "memory");
        break;
    case 4:
        tmp = field_800EEB8C;
        start = (u32)(out = tmp);
        embedded_image_type4_decode(src, &out);
align:
        field_800EEB8C = (byte *)(((u32)out + 3) & ~3);
        __asm__("" : : : "memory");
        break;
    case 5: {
        u32 *fighter_header = (u32 *)src;
        u32 dimensions;
        int groups;
        u32 rows;
        start = (u32)field_800EEB8C;
        decode_fighter_image_blocks((Table *)(src + fighter_header[1]), fighter_header + 3, fighter_header[2], (u32 *)start);
        dimensions = fighter_header[2];
        groups = dimensions & 0xFFFF;
        rows = dimensions >> 16;
        /* Four-pixel groups and paired rows govern cursor growth. */
        groups = (groups + 3) >> 2;
        rows = (rows + 1) & ~1;
        field_800EEB8C = (byte *)((u32)field_800EEB8C + ((groups * rows) << 2));
        break;
    }
    }
    return (int)start;
}
