#include "draw_queue.h"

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
