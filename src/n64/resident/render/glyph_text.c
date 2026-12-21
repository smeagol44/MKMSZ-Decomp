#include "glyph_text.h"
#include "draw_queue.h"

extern int field_800ED930, field_802ECD98, field_802C0FEC;
extern u32 draw_peek_node(void);
extern void draw_submit_by_texture(int);
extern int palette_acquire(byte *, short, short);

/* The two passes use the same offsets. Some symbols also change Y. */
#define SYMBOL(ch, offset) else if (c == ch) index = base + offset
#define PUNCTUATION \
    SYMBOL('?', 0x23); \
    SYMBOL('(', 0x1E); \
    SYMBOL(')', 0x1F); \
    SYMBOL('!', 0x2D); \
    SYMBOL('"', 0x30); \
    SYMBOL('#', 0x1B); \
    SYMBOL(0x60, 0x2F); \
    SYMBOL('*', 0x31); \
    SYMBOL('+', 0x22); \
    SYMBOL('/', 0x24); \
    SYMBOL('=', 0x32); \
    SYMBOL('@', 0x2E); \
    SYMBOL('~', 0x26); \
    SYMBOL('^', 0x27); \
    SYMBOL('[', 0x28); \
    SYMBOL('{', 0x2B); \
    SYMBOL('}', 0x2C); \
    SYMBOL('&', 0x1D)

/* All four vertices use the first RGB triple. */
#define VERTEX(i, vx, vy, vs, vt) { \
    node->vertices.fields[i].x = vx; \
    node->vertices.fields[i].y = vy; \
    node->vertices.fields[i].z = 0; \
    node->vertices.fields[i].s = vs; \
    node->vertices.fields[i].t = vt; \
    node->vertices.fields[i].r = color[0][0]; \
    node->vertices.fields[i].g = color[0][1]; \
    node->vertices.fields[i].b = color[0][2]; \
    node->vertices.fields[i].a = 255; \
}

int glyph_draw_aligned_text(byte *p, int x, int y, int spacing, byte *palette, int base, int align)
{
    byte *start;
    int c, total = 0;
    byte color[4][4];
    int pal, i, space, index, dy, h, w;
    DrawNode *node;

    start = p;
    for (i = 0; i < 4; i++) {
        color[i][0] = 255;
        color[i][1] = 255;
        color[i][2] = 255;
    }
    pal = palette_acquire(palette + 4, 0x100, 0);
    space = glyphs[base].packed_width >> 8;
    while ((c = *(signed char *)p++)) {
        if (c >= 'A' && c <= 'Z') {
            int upper = base - 'A';
            index = c + upper;
        } else if (c >= '0' && c <= '9') index = base + c - 0x3A;
        SYMBOL('.', 0x20);
        SYMBOL(',', 0x21);
        SYMBOL('\'', 0x21);
        SYMBOL(':', 0x1A);
        SYMBOL(';', 0x25);
        SYMBOL('-', 0x29);
        PUNCTUATION;
        else if (c >= 'a' && c <= 'z') index = base + c - 0x2E;
        else {
            total += space;
            continue;
        }
        index = glyphs[index].packed_width >> 8;
        total += index + spacing;
    }
    if (align == 0) field_800ED930 = x;
    else if (align == 1) field_800ED930 = x - total / 2;
    else field_800ED930 = x - total;
    field_802ECD98 = y;
    field_802C0FEC = spacing;

    p = start;
    while ((c = *(signed char *)p++)) {
        dy = 0;
        if (c >= 'A' && c <= 'Z') {
            int upper = base - 'A';
            index = c + upper;
        } else if (c >= '0' && c <= '9') index = base + c - 0x3A;
        else if (c == '.') {
            index = base + 0x20;
            if (base == 0x47) dy = 6;
        } else if (c == ',') {
            index = base + 0x21;
            if (base == 0x47) dy = 6;
        } else if (c == '\'') {
            index = base + 0x21;
            if (base == 0x424) dy = -9;
            else {
                dy = -6;
                if (base == 0x47) dy = 0;
            }
        }
        SYMBOL(':', 0x1A);
        SYMBOL(';', 0x25);
        else if (c == '-') {
            index = base + 0x29;
            if (base == 0x47) dy = 3;
        }
        PUNCTUATION;
        else if (c >= 'a' && c <= 'z') {
            index = base + c - 0x2E;
            if (base == 0x47 && ((c != 'b') & (c != 'd')) &&
                ((c != 'k') & (c != 'f')) &&
                (((u32)(c - 'h') >= 2) & (c != 'j')) &&
                ((c != 'l') & (c != 't'))) dy = 3;
        } else {
            field_800ED930 += space;
            continue;
        }
        node = (DrawNode *)draw_peek_node();
        node->kind = DRAW_TEXTURED_RECT;
        node->tiles = 0;
        node->texture = index;
        node->palette = pal - 0x80;
        node->mode = 0x0C087008;
        node->combine = 1;
        w = glyphs[index].packed_width >> 8;
        h = glyphs[index].height;
        /* Reuse the index register for width across submission. */
        index = w;

        VERTEX(0, field_800ED930, field_802ECD98 + dy, 0, 0);
        VERTEX(1, field_800ED930 + index, field_802ECD98 + dy + h, index, h);
        VERTEX(2, 0, 0, 0, 0);
        VERTEX(3, 0, 0, 1, 1);
        draw_submit_by_texture(0);
        field_800ED930 += index + field_802C0FEC;
    }
    return total;
}

/* Fixed glyph range and palette. Unrecognized characters advance by
 * the width of 'A' without allocating a node or adding spacing. */
void glyph_draw_fixed_text(byte *p)
{
    int c;
    byte color[4][4];
    int i, space, h;
    register u32 w __asm__("$16");
    int index;
    register int next __asm__("$2");
    DrawNode *node;

    for (i = 0; i < 4; i++) {
        color[i][0] = 255;
        color[i][1] = 255;
        color[i][2] = 255;
    }
    space = glyphs[0x320].packed_width >> 8;
    while ((c = *(signed char *)p++)) {
        if (c >= 'A' && c <= 'Z') index = 0x320 + c - 'A';
        else if (c >= '0' && c <= '9') index = 0x33A + c - '0';
        else if (c == '\'') index = 0x351;
        else {
            next = field_800ED930 + space;
            goto advance;
        }
        node = (DrawNode *)draw_peek_node();
        node->kind = DRAW_TEXTURED_RECT;
        node->tiles = 0;
        node->texture = index;
        node->palette = 0x141;
        node->mode = 0x0C087008;
        node->combine = 1;
        w = glyphs[index].packed_width;
        h = glyphs[index].height;
        index = w >> 8;

        VERTEX(0, field_800ED930, field_802ECD98, 0, 0);
        VERTEX(1, field_800ED930 + index, field_802ECD98 + h, index, h);
        VERTEX(2, 0, 0, 0, 0);
        VERTEX(3, 0, 0, 1, 1);
        draw_submit_by_texture(0);
        index += field_802C0FEC;
        next = field_800ED930 + index;
advance:
        field_800ED930 = next;
    }
}
