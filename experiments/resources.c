/* Independent, finite alternatives to reproduce the resource matches.
 * Each target is scored separately. Review a winning expression in its unit. */
typedef unsigned char byte;
typedef struct { short index, active, size, field6; } Handle;
typedef struct { byte *source; short refs, handle; } Palette;
extern Handle handles[];
extern Palette cache[];
extern short palette_sizes[];
extern byte palette_error[];
extern int func_80003138(byte *);
extern void palette_upload(byte *, short, short, short);

int palette_new(byte *source, short count, short mode)
{
    int i;
    Handle *p;
    PERM_GENERAL(p = handles + 0x140; i = 0x140;,i = 0x140; p = handles + 0x140;)
    for (; i < 0x240; i++, p++) {
        if (PERM_GENERAL(handles[i].active,p->active) == -1) {
            palette_upload(source, count, i, mode);
            return i;
        }
    }
    return func_80003138(palette_error);
}

int palette_acquire(byte *source, short count, short mode)
{
    int i, id;
    Handle *h;
    short *used;
    PERM_GENERAL(i = 0; used = palette_sizes;,used = palette_sizes; i = 0;)
    for (; i < 0x240; i++, used++) {
        if (PERM_GENERAL(*used,palette_sizes[i]) && cache[i].source == source) {
            PERM_GENERAL(cache[i].refs++; return cache[i].handle;,break;)
        }
    }
    if (i < 0x240) {
        cache[i].refs++;
        return cache[i].handle;
    }
    id = palette_new(source, count, mode);
    if (id >= 0) {
        h = &handles[id];
        cache[h->index].source = source;
        cache[h->index].refs++;
        cache[h->index].handle = id;
    }
    return id;
}
