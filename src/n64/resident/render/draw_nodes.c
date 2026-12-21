#include "draw_queue.h"
#include "upload_queue.h"

typedef struct {
    short field0, slot;
    byte top, left, bottom, right;
} Tile;
typedef struct { short index, active, size, field6; } Handle;

extern Handle field_80290A00[];
extern int field_8009F6C8, field_8009F6D0[];
extern int field_8010BD18, field_802E82A4;
extern int field_800C11C4, field_800C1F70, field_8010BCA4;
extern int field_802C1AB4, field_802C1BD4, field_802ECD8C;

/* The queue builds pairs of words. The cursor advances for each command. */
#define EMIT(a, b) { Gfx *cmd = D_802C18F0++; cmd->w0 = (a); cmd->w1 = (b); }
#define SYNC() EMIT(0xE7000000, 0)
#define MODE(bits) EMIT(0xB900031D, bits)
#define FILTER(bits) EMIT(0xBA000C02, bits)
#define QUAD(p) { \
    EMIT(0x0400103F, (u32)(p)->vertices.fields - 0x80000000); \
    EMIT(0xB1020006, 0x20604); \
}
#define COORD(cmd, x, y) ((cmd) | (((x) & 0xFFF) << 12) | ((y) & 0xFFF))
#define LINE(bytes) (((((bytes) + 7) >> 3) & 0x1FF) << 9)

/* GCC 2.7.2 also emits these two inline definitions as adjacent resident
 * bodies at 80017180 and 800175D0. Keep their external linkage. */
/* Reload only when the cached rectangle fails to cover the requested one.
 * Both texture and palette loads end with a pipeline sync. */
__inline__ int bind_texture(int slot, int top, int left, int bottom, int right, int palette)
{
    int loaded = 0;
    if (slot != field_802C1AB4 || top < field_802C1BD4 || left < field_800C11C4 ||
        bottom > field_8010BCA4 || right > field_802ECD8C) {
        Texture *tex = &textures[slot];
        int width = tex->draw_w;
        loaded = 1;
        field_802C1AB4 = slot;
        field_802C1BD4 = top;
        field_800C11C4 = left;
        field_8010BCA4 = bottom;
        field_802ECD8C = right;
        if ((tex->flags & 0x180) == 0x80) {
            EMIT(0xFD480000 | ((width - 1) & 0xFFF), texture_ptr[slot] - 0x80000000);
            EMIT(0xF5480000 | LINE(right - left + 1), 0x07000000);
            EMIT(0xE6000000, 0);
            EMIT(COORD(0xF4000000, left * 4, top * 4), COORD(0x07000000, right * 4, bottom * 4));
            SYNC();
            EMIT(0xF5480000 | LINE(right - left + 1), 0);
            EMIT(COORD(0xF2000000, left * 4, top * 4), COORD(0, right * 4, bottom * 4));
        } else {
            EMIT(0xFD480000 | (((width >> 1) - 1) & 0xFFF), texture_ptr[slot] - 0x80000000);
            EMIT(0xF5480000 | LINE((right - left + 1) >> 1), 0x07000000);
            EMIT(0xE6000000, 0);
            EMIT(COORD(0xF4000000, left * 2, top * 4), COORD(0x07000000, right * 2, bottom * 4));
            SYNC();
            EMIT(0xF5400000 | LINE((right - left + 1) >> 1), 0);
            EMIT(COORD(0xF2000000, left * 4, top * 4), COORD(0, right * 4, bottom * 4));
        }
    }
    if (palette != field_800C1F70) {
        int index = field_80290A00[palette].index;
        loaded = 1;
        field_800C1F70 = palette;
        EMIT(0xFD100000, field_802E73E0[index] - 0x80000000);
        EMIT(0xE8000000, 0);
        EMIT(0xF5000100, 0x07000000);
        EMIT(0xE6000000, 0);
        EMIT(0xF0000000, 0x073FC000);
        SYNC();
    }
    return loaded;
}

__inline__ int draw_state(int mode, int combine, int synced)
{
    if (mode != field_8010BD18) {
        if (!synced) { synced = 1; SYNC(); }
        switch (mode) {
        case 0x0C084000: MODE(0x0F0A7008); break;
        case 0x0C087008: MODE(0x0F0A7008); break;
        case 0x00404240: MODE(0x00504240); break;
        case 0x00484340: MODE(0x005A4340); break;
        default: MODE(0x0F0A7008); break;
        }
        if (mode == 0x0C087008) {
            FILTER(0);
        } else if (field_8009F6C8 != 0) {
            FILTER(field_8009F6D0[field_8009F6C8]);
        }
        field_8010BD18 = mode;
    }
    if (combine != field_802E82A4) {
        if (!synced) { synced = 1; SYNC(); }
        switch (combine) {
        case 0: EMIT(0xFC121824, 0xFF33FFFF); break;
        case 1: EMIT(0xFC119623, 0xFF2FFFFF); break;
        case 2: EMIT(0xFCFFFFFF, 0xFFFE793C); break;
        }
        field_802E82A4 = combine;
    }
    return synced;
}

/* The tile stream uses a signed selector and a biased eight-byte stride.
 * Keep the address calculation unsigned until the caller uses the tile. */
__inline__ u32 draw_tile_address(int selector, u32 base)
{
    u32 entry = base + (short)selector * 8;
    entry -= 0x3FFC;
    return entry;
}

void draw_emit_textured_quad(DrawNode *p)
{
    short t0, s0, t1, s1;
    int i, slot, loaded;

    if (p->tiles) {
        Tile *tile = (Tile *)draw_tile_address(p->texture, (u32)p->tiles);
        slot = tile->slot;
        t0 = tile->top;
        s0 = tile->left;
        t1 = tile->bottom;
        s1 = tile->right;
    } else {
        slot = p->texture;
        t0 = 256;
        s0 = 256;
        t1 = 0;
        s1 = 0;
        for (i = 0; i < 4; i++) {
            short s = p->vertices.fields[i].s >> 5;
            short t = p->vertices.fields[i].t >> 5;
            if (t < t0) t0 = t;
            if (t > t1) t1 = t;
            if (s < s0) s0 = s;
            if (s > s1) s1 = s;
        }
    }
    loaded = bind_texture(slot, t0, s0, t1, s1, p->palette);
    draw_state(p->mode, p->combine, loaded);
    QUAD(p);
}

void draw_emit_untextured_quad(DrawNode *p)
{
    draw_state(p->mode, p->combine, 0);
    EMIT(0xBB000000, -1);
    QUAD(p);
    EMIT(0xBB000001, -1);
}

/* Screen coordinates are quarter-pixels. Clipping a negative edge also
 * advances the texture origin according to the signed 10-bit-scaled step.
 * The X test narrows to a short, while the Y test uses the full product. */
#define CLIP(x) ((((u16)(x) * 4) & (~(short)((u16)(x) * 4) >> 31)) & 0xFFC)
#define DELTA(x, d) (((short)((u16)(x) * 4) * (short)((u16)(d) * 1024)) >> 7)
#define POS(v) ((v) & (~(v) >> 31))
#define NEG(v) ((v) & -((v) < 1))
#define OFFSET(x, d, test) \
    ((test) < 0 ? ((short)((u16)(d) * 1024) < 0 ? POS(DELTA(x, d)) : NEG(DELTA(x, d))) : 0)
#define S_OFFSET(p) OFFSET((p)->vertices.fields[0].x, (p)->vertices.fields[3].s, (short)((u16)(p)->vertices.fields[0].x * 4))
#define T_OFFSET(p) OFFSET((p)->vertices.fields[0].y, (p)->vertices.fields[3].t, (p)->vertices.fields[0].y * 4)

void draw_emit_texture_rect(DrawNode *p)
{
    int synced;
    int loaded = bind_texture(p->texture, p->vertices.fields[0].t, p->vertices.fields[0].s,
                              p->vertices.fields[1].t - 1, p->vertices.fields[1].s - 1, p->palette);
    synced = draw_state(p->mode, p->combine, loaded);
    if (!synced) SYNC();
    if (field_8009F6C8) FILTER(0);
    EMIT(0xBA001301, 0);
    EMIT(0xFA00FFFF, (u32)p->vertices.fields[0].r << 24 | p->vertices.fields[0].g << 16 |
         p->vertices.fields[0].b << 8 | p->vertices.fields[0].a);
    EMIT(COORD(0xE4000000, CLIP(p->vertices.fields[1].x), CLIP(p->vertices.fields[1].y)),
         COORD(0, CLIP(p->vertices.fields[0].x), CLIP(p->vertices.fields[0].y)));
    EMIT(0xB4000000,
         ((u32)(u16)(p->vertices.fields[2].s * 32 - S_OFFSET(p)) << 16) |
         ((p->vertices.fields[2].t * 32 - T_OFFSET(p)) & 0xFFFF));
    EMIT(0xB3000000, ((u32)p->vertices.fields[3].s << 26) | ((p->vertices.fields[3].t * 1024) & 0xFFFF));
    SYNC();
    if (field_8009F6C8) FILTER(field_8009F6D0[field_8009F6C8]);
    EMIT(0xBA001301, 0x80000);
}
