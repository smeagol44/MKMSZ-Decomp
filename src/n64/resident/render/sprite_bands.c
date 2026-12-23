#include "draw_queue.h"
#include "upload_queue.h"

#include "matrix_ops.h"
#include "sprite.h"

extern int field_8009F714;
extern void draw_brighten_quad_rgb(byte (*)[4]), draw_prepend_node(int), draw_submit_by_texture(int);
extern u32 draw_peek_node(void);

#define START(which) { \
    node = (DrawNode *)draw_peek_node(); \
    node->kind = which; \
    node->tiles = 0; \
    node->texture = p->texture; \
    node->palette = p->palette; \
    node->mode = p->mode; \
    node->combine = p->combine; \
}
#define COLOR(i, j) { \
    node->vertices.fields[i].r = p->color[j][0]; \
    node->vertices.fields[i].g = p->color[j][1]; \
    node->vertices.fields[i].b = p->color[j][2]; \
    node->vertices.fields[i].a = p->alpha; \
}

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define PROJECT(i, vx, vy, vs, vt) { \
    in[0] = vx; in[1] = vy; \
    if ((i) == 0) in[2] = p->pos[0][2]; \
    transform_current_point(in, out, &unused); \
    depth = out[2]; \
    node->vertices.fields[i].x = out[0]; \
    node->vertices.fields[i].y = out[1]; \
    node->vertices.fields[i].z = out[2]; \
    node->vertices.fields[i].s = vs; \
    node->vertices.fields[i].t = vt; \
    COLOR(i, i) \
}
#define STRIP() { \
    START(DRAW_TEXTURED_QUAD) \
    PROJECT(0, x, y, s, t) \
    PROJECT(1, x2, y, s2, t) \
    PROJECT(2, x2, y2, s2, t2) \
    PROJECT(3, x, y2, s, t2) \
    draw_submit_by_texture(p->key + ((depth / 4) >> field_8009F714)); \
}

/* Project each quad with the first corner's z. Only the last transformed
 * depth feeds the queue key. The third transform argument is unused. */
void draw_project_sprite_bands(Sprite *p)
{
    short in[4];
    int out[4], unused;
    DrawNode *node;
    int i, bands, step, height, limit, span, depth;
    short x, x2, y, y2, s, s2, t, t2, right;
    Texture *tex;
    short width;
    int occupied;

    draw_brighten_quad_rgb(p->color);
    tex = &textures[p->texture];
    width = tex->draw_w;
    span = p->pos[3][1] - p->pos[0][1];
    limit = 1800 / ((width + 7) & ~7);
    bands = tex->draw_h / limit;
    if (tex->draw_h % limit) bands++;
    height = span / bands;
    if (!height) return;
    step = (int)((u32)height << 5) * tex->draw_h / span;
    x = p->pos[0][0];
    y = p->pos[0][1];
    x2 = p->pos[1][0];
    /* Convert width into the starting texture coordinate at the crop. */
    right = (u32)(tex->draw_w - 1) << 5;
    if (p->actor_flags & 0x40) width = (u32)(width - p->crop_width) << 5;
    else width = 0;
    switch ((p->flags & 0x30) >> 4) {
    case 0:
        s = width; s2 = right; t = 0;
        break;
    case 1:
        s2 = width; s = right; t = 0;
        break;
    case 2:
        s = width; s2 = right; t = (u32)(tex->draw_h - 1) << 5;
        step = -step;
        break;
    case 3:
        s2 = width; s = right; t = (u32)(tex->draw_h - 1) << 5;
        step = -step;
        break;
    }

    for (i = 0; i < bands - 1; i++) {
        y2 = y + height;
        t2 = t + step;
        STRIP()
        y = y2;
        t = t2;
    }
    y2 = p->pos[3][1];
    t2 = 0;
    if (!(p->flags & 0x20)) t2 = (u32)(tex->draw_h - 1) << 5;
    /* If the remaining rows need too much space, split once more. */
    occupied = ((tex->draw_w + 7) & ~7) * ABS((t2 >> 5) - (t >> 5));
    if (occupied >= 2048) {
        y2 = (y + y2) / 2;
        t2 = (t + t2) / 2;
        STRIP()
        y = y2;
        t = t2;
    }
    y2 = p->pos[3][1];
    t2 = 0;
    if (!(p->flags & 0x20)) t2 = (u32)(tex->draw_h - 1) << 5;
    STRIP()
}

/* Rectangles store ordered bounds in vertices 0 and 1, starting coordinates
 * in vertex 2, and direction signs in vertex 3. */
#define SET(i, vx, vy, vs, vt) { \
    node->vertices.fields[i].x = vx; \
    node->vertices.fields[i].y = vy; \
    node->vertices.fields[i].z = 0; \
    node->vertices.fields[i].s = vs; \
    node->vertices.fields[i].t = vt; \
    COLOR(i, 0) \
}
#define RECTANGLE() { \
    START(DRAW_TEXTURED_RECT) \
    if (s < s2) { min_s = s; max_s = s2; } \
    else { min_s = s2; max_s = s; } \
    if (t < t2) { min_t = t; max_t = t2; } \
    else { min_t = t2; max_t = t; } \
    SET(0, x, y, min_s, min_t) \
    SET(1, x2, y2, max_s, max_t) \
    SET(2, 0, 0, s, t) \
    SET(3, 0, 0, ds, dt) \
    draw_prepend_node(p->key); \
}

void draw_sprite_rect_bands(Sprite *p)
{
    DrawNode *node;
    int i, limit, bands, step, height, width;
    short x, x2, y, y2, s, s2, t, t2, ds, dt;
    Texture *tex;
    short min_s, max_s, min_t, max_t;

    draw_brighten_quad_rgb(p->color);
    tex = &textures[p->texture];
    if (tex->draw_w == 256) width = 256;
    else if (tex->width == 256 || !(width = (tex->width >> 8) & 255)) width = tex->draw_w;
    limit = 2048 / (width + 8);
    bands = tex->draw_h / limit;
    if (tex->draw_h % limit) bands++;
    height = step = limit;
    x = p->pos[0][0];
    y = p->pos[0][1];
    x2 = x + width;
    switch ((p->flags & 0x30) >> 4) {
    case 0:
        s = 0; s2 = width; t = 0;
        ds = 1; dt = 1;
        break;
    case 1:
        s2 = 0; s = width; t = 0;
        ds = -1; dt = 1;
        break;
    case 2:
        s = 0; s2 = width; t = tex->draw_h;
        step = -step;
        ds = 1; dt = -1;
        break;
    case 3:
        s2 = 0; s = width; t = tex->draw_h;
        step = -step;
        ds = -1; dt = -1;
        break;
    }
    for (i = 0; i < bands - 1; i++) {
        y2 = y + height;
        t2 = t + step;
        RECTANGLE()
        y = y2;
        t = t2;
    }
    y2 = p->pos[0][1] + tex->draw_h;
    t2 = (p->flags & 0x20) ? 0 : tex->draw_h;
    RECTANGLE()
}
