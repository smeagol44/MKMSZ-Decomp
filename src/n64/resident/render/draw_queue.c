/* Order of the draw queue and quad colors. */
#include "draw_queue.h"
#include "actors.h"

typedef byte Color[4];

DrawNode *draw_current_node(void)
{
    return draw_node_cursor;
}

void draw_insert_by_texture(int key)
{
    DrawNode *before;
    int found = 0;
    if (draw_node_count < DRAW_SUBMIT_LIMIT) {
        key &= DRAW_BUCKET_MASK;
        before = &draw_buckets[key];
        /* Insert before the first matching texture, otherwise at the head. */
        while (before->next) {
            if (before->next->texture == ((volatile DrawNode *)draw_node_cursor)->texture) {
                found = 1;
                break;
            }
            before = before->next;
        }
        if (!found) before = &draw_buckets[key];
        draw_node_cursor->next = before->next;
        before->next = draw_node_cursor;
        draw_node_cursor++;
        draw_node_count++;
    }
}

/* Double RGB unless that would exceed 255, then rescale by the
 * largest original channel. Preserve the separate reads for that path
 * and the byte at +3. The three bindings reproduce GCC allocation. */
void draw_brighten_quad_rgb(Color *colors)
{
    int r, g, b;
    register int scale __asm__("$6");
    byte peak;
    register int full __asm__("$8") = 0xFF0000;
    register Color *p __asm__("$5") = colors;
    Color *end = p + 4;

    do {
        r = (*(volatile Color *)p)[0] * 2;
        g = (*(volatile Color *)p)[1] * 2;
        b = (*(volatile Color *)p)[2] * 2;
        if ((r < 256) && ((g < 256) & (b < 256))) goto emit;

        if ((r >= g) & (r >= b))
            peak = (*p)[0];
        else if ((g >= r) & (g >= b))
            peak = (*p)[1];
        else
            peak = (*p)[2];
        scale = full / peak;
        r = (*p)[0] * scale >> 16;
        g = (*p)[1] * scale >> 16;
        b = (*p)[2] * scale >> 16;
emit:
        (*p)[0] = r;
        (*p)[1] = g;
        (*p)[2] = b;
        ++p;
    } while ((int)p < (int)end);
}
