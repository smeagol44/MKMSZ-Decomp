typedef struct Region {
    int pad0[3];
    int x, y, z;
    int frame[8];
    short pad38;
    short count;
    int *frames;
    int pad40;
    int index;
} Region;
extern Region *field_80111FF8;
int func_80038488(int id, int other) {
    Region *base; Region *r; Region *s; int i; int *src, *dst;
    base = field_80111FF8;
    r = (Region *)((unsigned)(id * sizeof(Region)) + (unsigned)base);
    i = r->index;
    i--;
    if (i <= 0) i = ((Region *)((unsigned)(other * sizeof(Region)) + (unsigned)base))->count - 1;
    s = (Region *)((unsigned)(other * sizeof(Region)) + (unsigned)base);
    r->index = i;
    src = s->frames + i * 8;
    dst = r->frame;
    *dst++ = *src++; *dst++ = *src++; *dst++ = *src++; *dst++ = *src++; *dst++ = *src++;
    if (id != other) {
        *dst++ = *src++ - (s->frames[13] - r->x);
        *dst++ = *src - (s->frames[14] - r->y);
        *dst = src[1] - (s->frames[15] - r->z);
    } else {
        *dst++ = *src++;
        *dst++ = *src;
        *dst = src[1];
    }
    return i;
}
