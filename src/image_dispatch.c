#include "fighter_image.h"

extern byte *field_800EEB8C;
extern void func_8000339C(byte *, byte **);
extern void func_80003428(byte *, byte **);

int func_8000322C(byte *src)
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
        func_8000339C(src, &out);
        goto align;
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
        func_80003428(src, &out);
align:
        field_800EEB8C = (byte *)(((u32)out + 3) & ~3);
        __asm__("" : : : "memory");
        break;
    case 5: {
        u32 *header = (u32 *)src;
        u32 size;
        int w;
        u32 h;
        start = (u32)field_800EEB8C;
        func_80065E00((Table *)(src + header[1]), header + 3, header[2], (u32 *)start);
        size = header[2];
        w = size & 0xFFFF;
        h = size >> 16;
        w = (w + 3) >> 2;
        h = (h + 1) & ~1;
        field_800EEB8C = (byte *)((u32)field_800EEB8C + ((w * h) << 2));
        break;
    }
    }
    return (int)start;
}
