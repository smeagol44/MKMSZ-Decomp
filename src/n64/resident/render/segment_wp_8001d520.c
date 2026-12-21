#include "glyph_text.h"
#include "draw_queue.h"

extern u32 draw_peek_node(void);
extern void draw_submit_by_texture(int);
extern int field_800ED930, field_802ECD98, field_802C0FEC;

#define VERTEX(n, vx, vy, vs, vt)         \
    node->vertices.fields[n].x = vx;             \
    node->vertices.fields[n].y = vy;             \
    node->vertices.fields[n].z = 0;              \
    node->vertices.fields[n].s = vs;             \
    node->vertices.fields[n].t = vt;             \
    node->vertices.fields[n].r = color[0][0];    \
    node->vertices.fields[n].g = color[0][1];    \
    node->vertices.fields[n].b = color[0][2];    \
    node->vertices.fields[n].a = 0xFF

void glyph_draw_at_cursor(int index, int palette_id)
{
    int glyph = index;
    byte color[4][4];
    DrawNode *node;
    int i, w, h;

    for (i = 0; i < 4; i++) {
        color[i][0] = 0xFF;
        color[i][1] = 0xFF;
        color[i][2] = 0xFF;
    }
    w = glyphs[glyph].packed_width >> 8;
    h = glyphs[glyph].height;
    node = (DrawNode *)draw_peek_node();
    node->kind = DRAW_TEXTURED_RECT;
    node->tiles = 0;
    node->texture = glyph;
    node->palette = palette_id - 0x80;
    node->mode = 0x0C087008;
    node->combine = 1;
    VERTEX(0, field_800ED930, field_802ECD98, 0, 0);
    VERTEX(1, field_800ED930 + w, field_802ECD98 + h, w, h);
    VERTEX(2, 0, 0, 0, 0);
    VERTEX(3, 0, 0, 1, 1);
    draw_submit_by_texture(0);
    field_800ED930 += w + field_802C0FEC;
}
