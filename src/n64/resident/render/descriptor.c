#include "actors.h"

typedef struct {
    u32 offset, dimensions;
    u16 dx, dy;
} Frame;
typedef struct {
    u16 flags, field2;
    int field4;
    short draw_w, draw_h;
    int fieldC;
} TextureView;
typedef struct { short index, active, size, field6; } PaletteView;

extern TextureView textures[];
extern PaletteView actor_palette_table[];
extern int palette_acquire(byte *, short, short);
extern u32 palette_offset[];

void set_actor_channels(Actor *a, signed char value)
{
    a->channels[0][0] = a->channels[1][0] = a->channels[2][0] =
    a->channels[0][1] = a->channels[1][1] = a->channels[2][1] =
    a->channels[0][2] = a->channels[1][2] = a->channels[2][2] =
    a->channels[0][3] = a->channels[1][3] = a->channels[2][3] = value;
}

void actor_render_descriptor_bind(Actor *a, u32 *entry)
{
    int same = -(entry == a->descriptor);
    Frame *frame;
    Bounds *b;
    int alternate, id;
    a->descriptor = entry;
    frame = (Frame *)*entry;
    frame = (Frame *)((u32)frame + (u32)a->base);
    b = a->bounds;
    b->pixels = a->base + frame->offset;
    a->dimensions = b->size.packed = frame->dimensions;
    b->flip = a->render & 0x30;
    switch (b->flip >> 4) {
    case 0:
        b->dx = frame->dx;
        b->dy = frame->dy;
        break;
    case 1:
        b->dx = b->size.pair.width - frame->dx;
        b->dy = frame->dy;
        break;
    case 2:
        b->dx = frame->dx;
        b->dy = b->size.pair.height - frame->dy;
        break;
    case 3:
        b->dx = b->size.pair.width - frame->dx;
        b->dy = b->size.pair.height - frame->dy;
        break;
    }
    if (!(a->render & 0x40)) {
        a->width = b->size.pair.width;
        a->height = b->size.pair.height;
        a->texture = a->texture_copy;
        return;
    }
    /* A repeated descriptor suppresses the optional preceding texture ID. */
    alternate = same;
    if (!alternate) {
        alternate = ((int *)frame)[-1];
        if (!alternate) a->frame_pending++;
    } else {
        alternate = 0;
        a->frame_pending++;
    }
    id = (short)a->texture_copy;
    if (alternate) id = alternate;
    textures[id].draw_w = (b->size.pair.width + 3) & ~3;
    textures[id].draw_h = b->size.pair.height;
    a->texture = id;
    a->palette_active = actor_palette_table[(short)a->palette].active;
    a->field6A = textures[id].field2 & 255;
    a->field6C = textures[id].field2 >> 8;
    a->width = b->size.pair.width;
    a->height = b->size.pair.height;
}

void actor_apply_normal_palette(void)
{
    Actor *a = g_current_controller->actor;
    short i;
    a->render |= 0x1000;
    a->palette = palette_acquire(a->base + palette_offset[a->kind] + 4, 256, 0) - 0x80;
    a->palette_active = actor_palette_table[(short)a->palette].active;
    for (i = 0; i < 4; i++)
        a->channels[0][i] = a->channels[1][i] = a->channels[2][i] = -128;
}
