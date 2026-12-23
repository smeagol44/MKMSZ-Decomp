#include "draw_queue.h"
#include "draw_brightness.h"

void draw_submit_by_texture(int key)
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

void draw_prepend_node(int key)
{
    DrawNode *before;
    if (draw_node_count < DRAW_SUBMIT_LIMIT) {
        key &= DRAW_BUCKET_MASK;
        before = &draw_buckets[key];
        draw_node_cursor->next = before->next;
        before->next = draw_node_cursor;
        draw_node_cursor++;
        draw_node_count++;
    }
}

void draw_emit_buckets(void)
{
    DrawNode *node;
    int bucket;

    /* Complete the optional brightness pass before any commands are emitted. */
    if (draw_brightness_table[0] != DRAW_RGB_UNITY) {
        for (bucket = DRAW_BUCKET_MASK; bucket >= 0; bucket--) {
            for (node = draw_buckets[bucket].next; node != 0; node = node->next)
                draw_scale_node_rgb(node);
        }
    }
    for (bucket = DRAW_BUCKET_MASK; bucket >= 0; bucket--) {
        for (node = draw_buckets[bucket].next; node != 0; node = node->next)
            field_8009F708[node->kind](node);
    }
}
