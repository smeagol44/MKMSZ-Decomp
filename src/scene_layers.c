#include "sprite.h"
#include "upload_queue.h"

/* File offsets lead to a 16-byte layer header, then 24-byte pieces. */
typedef struct {
    byte r, g, b, stop;
    u32 x, y;
    u16 dx, dy;
    int flags;
    short palette, texture;
} Piece;

typedef struct {
    u32 x, y;
    int pad[2];
} Layer;

extern byte *field_80111EA8;
extern int field_8009F6F4[];
extern byte field_8009F704[];
extern void draw_clear_palette_first_color(int);

/* Reload each component for all four vertices. */
#define SHADE(c, f) do {                                  \
    register int col __asm__("$2");                       \
    col = q->f; p.color[0][c] = col + a->channels[c][0]; \
    col = q->f; p.color[1][c] = col + a->channels[c][0]; \
    col = q->f; p.color[2][c] = col + a->channels[c][0]; \
    col = q->f; p.color[3][c] = col + a->channels[c][0]; \
} while (0)

void scene_draw_layer_sprites(Actor *a)
{
    Sprite p;
    register int i __asm__("$21");
    int *offsets;
    register int incoming __asm__("$19");
    int mode;
    register int one __asm__("$30");

    /* The prologue sets the layer index and constant before loading
     * the offset table. Capture s3 until a recognized mode replaces it. */
    i = 0;
    one = 1;
    __asm__("" : "=r"(incoming) : "r"(i), "r"(one) : "memory");
    mode = incoming;

    offsets = (int *)a->base;
    for (; i < 17; i++, offsets++) {
        Layer *layer = (Layer *)(field_80111EA8 + *offsets);
        Piece *q = (Piece *)(layer + 1);
        u32 x = layer->x;
        u32 y = layer->y;
        /* Keep the first piece address separate from its header. */
        __asm__("" : "=r"(q) : "0"(q));
        for (; !q->stop; q++) {
            int right, bottom;
            p.pos[0][0] = q->x - q->dx - x;
            p.pos[0][1] = q->y - q->dy - y;
            right = p.pos[0][0] + textures[q->texture].draw_w;
            bottom = p.pos[0][1] + textures[q->texture].draw_h;
            if ((p.pos[0][0] > 320) | (right < 0)) continue;
            if ((p.pos[0][1] > 240) | (bottom < 0)) continue;

            SHADE(0, r);
            SHADE(1, g);
            SHADE(2, b);
            p.texture = q->texture;
            p.palette = q->palette - 128;
            p.flags = 0;
            p.combine = 1;
            p.key = 1000;
            if (q->flags & 15) {
                int selector;
                draw_clear_palette_first_color(p.palette);
                selector = q->flags & 15;
                /* Other nibbles retain the previous index. See the six
                 * source files checked by tools/trace_scene_draw.py. */
                switch (selector) {
                case 1: mode = 1; break;
                case 2: mode = 0; break;
                case 4: mode = 3; break;
                case 8: mode = 2; break;
                }
                p.mode = *(int *)((u32)field_8009F6F4 + (u32)mode * 4);
                p.alpha = *(byte *)((u32)field_8009F704 + (u32)mode);
            } else {
                p.alpha = 255;
                p.mode = 0x0C087008;
            }
            draw_sprite_rect_bands(&p);
        }
    }
}
