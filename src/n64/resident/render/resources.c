#include "texture_table.h"
#include "resource_calls.h"
#include "palette_slots.h"
typedef unsigned int u32;
typedef unsigned char byte;
#include "upload_queue.h"

extern u32 texture_top, resource_floor, texture_mode;
extern int palette_mode;
extern int debug_print_stub(byte *);
extern byte palette_error[], handle_error[];
int palette_new(byte *, short, short);
void palette_free(short);

extern void init_texture_4bpp(int, short, short, short);

void reserve_texture_8bpp(short width, short height, short slot, int extra0, int extra1, int extra2)
{
    init_texture_8bpp(0, width, height, slot);
    textures[slot].slot.storage = TEXTURE_FIXED_8BPP;
    textures[slot].slot.busy = 0;
}

void reserve_texture_4bpp(int width, short height, short slot, int extra0, int extra1, int extra2)
{
    init_texture_4bpp(0, width, height, slot);
    textures[slot].slot.storage = TEXTURE_FIXED_4BPP;
    textures[slot].slot.busy = 0;
}

int texture_acquire(short width, short height)
{
    Texture *t;
    int i, size;
    u32 addr;
    for (i = TEXTURE_POOL_FIRST; i < TEXTURE_POOL_END; i++) {
        t = &textures[i];
        if (!t->slot.busy && t->slot.storage > 0 && t->width >= width && t->height >= height) {
            t->slot.busy = 1;
            return i;
        }
    }
    for (i = TEXTURE_POOL_FIRST; i < TEXTURE_POOL_END; i++) {
        t = &textures[i];
        if (!t->slot.busy && !t->slot.storage) break;
    }
    if (i == TEXTURE_POOL_END) return -1;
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
    t->flags = (texture_mode << 5) | TEXTURE_8BPP;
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
        i = TEXTURE_POOL_FIRST;
        t = &textures[TEXTURE_POOL_FIRST];
        base = addr;
        for (; i < TEXTURE_POOL_END; i++, t++) {
            slot = &t->slot;
            if (i != id && slot->busy && !slot->storage &&
                base < texture_ptr[i] && texture_ptr[i] < next)
                next = texture_ptr[i];
        }
        texture_top = next;
    }
}

/* This resets reference tracking without walking or freeing handles. */
void palette_cache_reset(void)
{
    int i;
    for (i = 0; i < PALETTE_SELECTOR_COUNT; i++) {
        cache[i].refs = 0;
        cache[i].source = 0;
        cache[i].handle = 0;
    }
}

/* A cache hit is keyed by source address alone. Count and mode are
 * forwarded only on a miss. The handle and cache index differ by 0x80. */
int palette_acquire(byte *source, short count, short mode)
{
    int i, id;
    PaletteHandle *h;
    for (i = 0; i < PALETTE_SELECTOR_COUNT; i++) {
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
    PaletteHandle *h = &handles[id];
    /* The entry is shared until the last release. */
    if (--cache[h->index].refs == 0) {
        palette_free(id);
        cache[h->index].source = 0;
    }
}

void palette_upload(byte *source, int count_word, short id, short mode)
{
    /* The global palette mode controls the transfer length. The fourth
     * argument is still supplied by callers but has no effect here. */
    short count = count_word;
    PaletteHandle *h;
    if (count > 256) count = 256;
    if (!palette_mode) count = 256;
    if (id - PALETTE_BIAS < 0) debug_print_stub(handle_error);
    h = &handles[id];
    h->size = (unsigned short)(id - 0x100) < 0x40 ? PALETTE_PRESERVED : 256;
    h->index = id - PALETTE_BIAS;
    h->active = id - PALETTE_BIAS;
    palette_sizes[id - PALETTE_BIAS] = h->size;
    if (!palette_buffer[id]) {
        palette_buffer[id] = resource_floor;
        resource_floor += count * 2;
    }
    queue_image_upload(UPLOAD_PALETTE, source, id - PALETTE_BIAS, count, 0);
    drain_image_uploads(1);
}

int palette_new(byte *source, short count, short mode)
{
    int i;
    PaletteHandle *p;
    i = PALETTE_DYNAMIC_FIRST;
    p = handles + PALETTE_DYNAMIC_FIRST;
    for (; i < PALETTE_DYNAMIC_END; i++, p++) {
        if (p->active == PALETTE_FREE) {
            palette_upload(source, count, i, mode);
            return i;
        }
    }
    return debug_print_stub(palette_error);
}

void palette_free(short id)
{
    PaletteHandle *h = &handles[id];
    /* The backing pointer survives for the next upload to this handle. */
    h->active = PALETTE_FREE;
    palette_sizes[h->index] = 0;
}

void queue_image_upload(int kind, byte *source, int slot, int count, int height)
{
    /* The queue starts at -1. The caller is responsible for capacity. */
    ++upload_index;
    upload_queue[upload_index].kind = kind;
    upload_queue[upload_index].source = source;
    upload_queue[upload_index].slot = slot;
    upload_queue[upload_index].count = count;
    upload_queue[upload_index].height = height;
}

void queue_texture_frame(byte *data)
{
    short slot = *(short *)(data + 8);
    queue_image_upload(UPLOAD_TEXTURE, data + sizeof(TextureHeader), slot,
                  textures[slot].draw_w, textures[slot].draw_h);
}

void set_texture_render_mode(int slot, u32 mode)
{
    /* Clear bits 5 and 6. The caller supplies the unmasked mode. */
    textures[slot].flags = (textures[slot].flags & 0xFF9F) | (mode << 5);
}
