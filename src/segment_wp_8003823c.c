typedef struct Region {
    char pad0[0x18];
    int frame[8];
    short pad38;
    short count;
    int *frames;
    int pad40;
    int index;
} Region;
extern Region *field_80111FF8;
int func_8003823C(int id) {
    Region *base; Region *r; int i; int *src, *dst; int off;
    base = field_80111FF8; off = id * sizeof(Region); r = (Region *)((unsigned)off + (unsigned)base);
    i = r->index;
    i++;
    if (i >= r->count) i = 1;
    r->index = i;
    src = r->frames + i * 8;
    dst = r->frame;
    *dst++ = *src++; *dst++ = *src++; *dst++ = *src++; *dst++ = *src++;
    *dst++ = *src++; *dst++ = *src++; *dst++ = *src++; *dst++ = *src++;
    return i;
}
