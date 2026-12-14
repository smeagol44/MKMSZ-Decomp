/* Test lifetimes across the second slot search and the floor check. */
typedef unsigned int u32;
typedef struct {
    short flags, field2, width, height, draw_w, draw_h, storage, busy;
} Texture;
extern Texture textures[];
extern u32 texture_ptr[], texture_top, resource_floor, texture_mode;

int texture_acquire(short width, short height)
{
    Texture *t;
    int i;
    u32 addr;
    PERM_GENERAL(short,int,u32) aligned;
    for (i = 0x200; i < 0x300; i++) {
        t = &textures[i];
        if (!t->busy && t->storage > 0 && t->width >= width && t->height >= height) {
            t->busy = 1;
            return i;
        }
    }
    for (i = 0x200; i < 0x300; i++) {
        t = &textures[i];
        if (!t->busy && !t->storage) break;
    }
    if (i == 0x300) return -1;
    aligned = PERM_GENERAL((width + 31) & ~31,(short)((width + 31) & ~31));
    addr = (texture_top - (short)aligned * height) & ~7u;
    PERM_GENERAL(width = aligned;,)
    PERM_GENERAL(if (addr < resource_floor) return -1;,if (addr < resource_floor) goto full;)
    PERM_GENERAL(texture_ptr[i] = addr; texture_top = addr;,texture_top = texture_ptr[i] = addr;,texture_top = addr; texture_ptr[i] = addr;)
    width = aligned;
    t->draw_w = width;
    t->draw_h = height;
    t->busy = 1;
    t->width = width;
    t->height = height;
    t->flags = (texture_mode << 5) | 0x80;
    return i;
full:
    return -1;
}
