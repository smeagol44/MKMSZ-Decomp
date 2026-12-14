/* Partial views of texture slots, palette handles and their independent cache. */
typedef unsigned int u32;
typedef unsigned char byte;
typedef struct { short storage, busy; } TextureSlot;
typedef struct {
    short flags, field2, width, height, draw_w, draw_h;
    TextureSlot slot;
} Texture;
typedef struct { short index, active, size, field6; } Handle;
typedef struct { byte *source; short refs, handle; } Palette;

extern Texture textures[];
extern u32 texture_ptr[], texture_top, resource_floor, texture_mode;
extern Handle handles[];
extern Palette cache[];
extern short palette_sizes[];
extern u32 palette_buffer[];
extern int palette_mode;
extern int func_80003138(byte *);
extern byte palette_error[], handle_error[];
extern void func_8001D6EC(int, byte *, int, int, int);
extern void func_8001D7F0(int);
int palette_new(byte *, short, short);
void palette_free(short);

extern void func_8001BF70(int, short, short, short);
extern void func_8001C110(int, short, short, short);

void func_8001C0AC(short a, short b, short slot)
{
    func_8001BF70(0, a, b, slot);
    textures[slot].slot.storage = 2;
    textures[slot].slot.busy = 0;
}

void func_8001C250(short a, short b, short slot)
{
    func_8001C110(0, a, b, slot);
    textures[slot].slot.storage = 1;
    textures[slot].slot.busy = 0;
}

int texture_acquire(short width, short height)
{
    Texture *t;
    int i, size;
    u32 addr;
    for (i = 0x200; i < 0x300; i++) {
        t = &textures[i];
        if (!t->slot.busy && t->slot.storage > 0 && t->width >= width && t->height >= height) {
            t->slot.busy = 1;
            return i;
        }
    }
    for (i = 0x200; i < 0x300; i++) {
        t = &textures[i];
        if (!t->slot.busy && !t->slot.storage) break;
    }
    if (i == 0x300) return -1;
    width = (width + 31) & ~31;
    size = width * height;
    addr = texture_top - size;
    addr &= ~7u;
    if (addr < resource_floor) return -1;
    texture_ptr[i] = addr;
    texture_top = addr;
    t->draw_w = width;
    t->draw_h = height;
    t->slot.busy = 1;
    t->width = width;
    t->height = height;
    t->flags = (texture_mode << 5) | 0x80;
    return i;
}

void texture_release(int id)
{
    Texture *t = &textures[id];
    extern byte texture_limit[];
    u32 next = (u32)texture_limit;
    u32 addr;
    int i;
    u32 base;
    TextureSlot *slot;
    if (t->slot.busy) {
        t->slot.busy = 0;
        if (t->slot.storage > 0) return;
        addr = texture_ptr[id];
        if (addr != texture_top) return;

        /* Only releasing the top allocation requires finding its successor. */
        i = 0x200;
        t = &textures[0x200];
        base = addr;
        for (; i < 0x300; i++, t++) {
            slot = &t->slot;
            if (i != id && slot->busy && !slot->storage &&
                base < texture_ptr[i] && texture_ptr[i] < next)
                next = texture_ptr[i];
        }
        texture_top = next;
    }
}

void palette_cache_reset(void)
{
    int i;
    for (i = 0; i < 0x240; i++) {
        cache[i].refs = 0;
        cache[i].source = 0;
        cache[i].handle = 0;
    }
}

int palette_acquire(byte *source, short count, short mode)
{
    int i, id;
    Handle *h;
    for (i = 0; i < 0x240; i++) {
        if (palette_sizes[i] && cache[i].source == source) goto found;
    }
    id = palette_new(source, count, mode);
    if (id < 0) goto failed;
    h = &handles[id];
    cache[h->index].source = source;
    cache[h->index].refs++;
    cache[h->index].handle = id;
    return id;
found:
    cache[i].refs++;
    return cache[i].handle;
failed:
    return id;
}

void palette_release(short id)
{
    Handle *h = &handles[id];
    if (--cache[h->index].refs == 0) {
        palette_free(id);
        cache[h->index].source = 0;
    }
}

void palette_upload(byte *source, short count, short id, short mode)
{
    Handle *h;
    if (count > 256) count = 256;
    if (!palette_mode) count = 256;
    if (id - 0x80 < 0) func_80003138(handle_error);
    h = &handles[id];
    h->size = (unsigned short)(id - 0x100) < 0x40 ? 512 : 256;
    h->index = id - 0x80;
    h->active = id - 0x80;
    palette_sizes[id - 0x80] = h->size;
    if (!palette_buffer[id]) {
        palette_buffer[id] = resource_floor;
        resource_floor += count * 2;
    }
    func_8001D6EC(2, source, id - 0x80, count, 0);
    func_8001D7F0(1);
}

int palette_new(byte *source, short count, short mode)
{
    int i;
    Handle *p;
    i = 0x140;
    p = handles + 0x140;
    for (; i < 0x240; i++, p++) {
        if (p->active == -1) {
            palette_upload(source, count, i, mode);
            return i;
        }
    }
    return func_80003138(palette_error);
}

void palette_free(short id)
{
    Handle *h = &handles[id];
    h->active = -1;
    palette_sizes[h->index] = 0;
}

typedef struct { unsigned short width; byte pad[14]; } Glyph;
extern unsigned short width_space;
extern unsigned short width_comma;
extern unsigned short width_dash;
extern unsigned short width_dot;
extern unsigned short width_apostrophe;
extern unsigned short width_question;
extern Glyph glyphs[];

/* High byte of the texture width. Space alone uses an unsigned width
 * and omits the inter-character adjustment. */
int text_width(signed char *text, int spacing)
{
    int total = 0;
    int space = width_space >> 8;
    int c;
    int i;
    while ((c = *text++)) {
        if (c == ' ') total += space;
        else if (c == ',') total += (signed char)(width_comma >> 8) + spacing;
        else if (c == '-') total += (signed char)(width_dash >> 8) + spacing;
        else if (c == '.') total += (signed char)(width_dot >> 8) + spacing;
        else if (c == 39) total += (signed char)(width_apostrophe >> 8) + spacing;
        else if (c == '?') total += (signed char)(width_question >> 8) + spacing;
        else {
            if (c >= '0' && c <= '9') i = c + 0x3BC;
            else i = c + 0x391;
            total += (signed char)(glyphs[i].width >> 8) + spacing;
        }
    }
    return total;
}

typedef struct {
    byte *source;
    int kind, slot, count, field10;
} Upload;

extern Upload upload_queue[];
extern int upload_index;

void func_8001D6EC(int kind, byte *source, int slot, int count, int arg)
{
    ++upload_index;
    upload_queue[upload_index].kind = kind;
    upload_queue[upload_index].source = source;
    upload_queue[upload_index].slot = slot;
    upload_queue[upload_index].count = count;
    upload_queue[upload_index].field10 = arg;
}

void func_8001BC4C(byte *data)
{
    short slot = *(short *)(data + 8);
    func_8001D6EC(1, data + 12, slot, textures[slot].draw_w, textures[slot].draw_h);
}

void func_80024108(int slot, u32 mode)
{
    textures[slot].flags = (textures[slot].flags & 0xFF9F) | (mode << 5);
}
