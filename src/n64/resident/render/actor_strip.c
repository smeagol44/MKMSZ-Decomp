#include "draw_queue.h"
#include "matrix_ops.h"
#include "view_vector.h"

extern int field_800B7590, view_relative_position[3];
extern int view_translation_x, view_translation_y, view_translation_z;
extern Transform field_802C17C8, view_matrix;
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern void draw_brighten_quad_rgb(byte (*)[4]), draw_submit_by_texture(int);
extern u32 draw_peek_node(void);

/* Partial header followed by count eight-byte points at +0x38. */
typedef struct {
    u32 x, y, z, count;
    short layer;
    byte pad[0x26];
    short points[0][4];
} Strip;

#define VERTEX(i, dx, vs, vt) { \
    node->vertices.fields[i].x = out[0] + (u32)(dx); \
    node->vertices.fields[i].y = out[1]; \
    node->vertices.fields[i].z = out[2]; \
    node->vertices.fields[i].s = vs; \
    node->vertices.fields[i].t = vt; \
    node->vertices.fields[i].r = color[i][0]; \
    node->vertices.fields[i].g = color[i][1]; \
    node->vertices.fields[i].b = color[i][2]; \
    node->vertices.fields[i].a = 255; \
}

void actor_draw_vertical_strip(Actor *a)
{
    short in[8];
    int delta[4], out[4];
    short direction[4];
    /* Packed Y:X. Big-endian N64 places X in the second halfword. */
    union { u32 word; u16 coord[2]; } screen[2];
    byte color[4][4];
    int unused, clipped;
    int first, top, i, height;
    DrawNode *node;
    Strip *p = (Strip *)a->base;

    transform_install_rotation(&view_matrix);
    view_relative_position[0] = p->x + view_translation_x;
    view_relative_position[1] = p->y + p->points[0][1] + view_translation_y;
    view_relative_position[2] = p->z + view_translation_z;
    transform_rotate_words((byte *)&view_matrix, view_relative_position, &field_802C17C8.x);
    transform_install_translation(&field_802C17C8);
    delta[0] = p->points[p->count - 1][0] - p->points[0][0];
    delta[1] = p->points[p->count - 1][1] - p->points[0][1];
    delta[2] = 0;
    vector_normalize_q12_short(delta, direction);
    /* The target computes the direction, then forces a vertical strip. */
    direction[0] = direction[2] = 0;
    direction[1] = 0x1000;
    height = p->points[p->count - 1][1] - p->points[0][1];
    in[0] = p->points[0][0];
    in[1] = p->points[0][1];
    in[2] = p->points[0][2];
    /* The stock loop anchors every step at the first point. */
    first = 0;
    top = 0;
    for (i = 0; i < 4; i++) {
        color[i][0] = a->channels[0][i];
        color[i][1] = a->channels[1][i];
        color[i][2] = a->channels[2][i];
    }
    draw_brighten_quad_rgb(color);
    while (top < height) {
        field_800B7590 = view_project_packed_point(in, &screen[0].word, &unused, &clipped);
        if ((u16)(screen[0].coord[1] + 16) < 357 &&
            (u16)(screen[0].coord[0] + 16) < 273 && !clipped) {
            node = (DrawNode *)draw_peek_node();
            node->kind = 0;
            node->tiles = 0;
            node->texture = 0x10;
            node->palette = a->palette;
            node->mode = 0x0C087008;
            node->combine = 0;
            transform_current_point(in, out, &clipped);
            VERTEX(0, 0, 0, 0);
            VERTEX(1, 4, 0x80, 0);
            in[0] = p->points[first][0] + (((top + 8) * direction[0]) >> 12);
            in[1] = p->points[first][1] + (((top + 8) * direction[1]) >> 12);
            transform_current_point(in, out, &clipped);
            VERTEX(2, 4, 0x80, 0x200);
            VERTEX(3, 0, 0, 0x200);
            field_800B7590 >>= 4;
            if (field_800B7590 >= 32) field_800B7590 = 31;
            draw_submit_by_texture(field_800B7590 + p->layer * 32u);
        } else {
            in[0] = p->points[first][0];
            in[1] = p->points[first][1] + (((top + 8) * 0x1000) >> 12);
        }
        top += 32;
    }
}
