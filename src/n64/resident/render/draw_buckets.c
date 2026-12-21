#include "draw_queue.h"
#include "draw_brightness.h"

void draw_submit_by_texture(int key)
{
    DrawNode *before;
    int found = 0;
    if (field_802E8234 < DRAW_SUBMIT_LIMIT) {
        key &= DRAW_BUCKET_MASK;
        before = &field_802D0E40[key];
        /* Insert before the first matching texture, otherwise at the head. */
        while (before->next) {
            if (before->next->texture == ((volatile DrawNode *)field_802C1BB8)->texture) {
                found = 1;
                break;
            }
            before = before->next;
        }
        if (!found) before = &field_802D0E40[key];
        field_802C1BB8->next = before->next;
        before->next = field_802C1BB8;
        field_802C1BB8++;
        field_802E8234++;
    }
}

void draw_prepend_node(int key)
{
    DrawNode *before;
    if (field_802E8234 < DRAW_SUBMIT_LIMIT) {
        key &= DRAW_BUCKET_MASK;
        before = &field_802D0E40[key];
        field_802C1BB8->next = before->next;
        before->next = field_802C1BB8;
        field_802C1BB8++;
        field_802E8234++;
    }
}

void draw_emit_buckets(void)
{
    DrawNode *node;
    int bucket;

    /* Complete the optional brightness pass before any commands are emitted. */
    if (field_800C1F80[0] != DRAW_RGB_UNITY) {
        for (bucket = DRAW_BUCKET_MASK; bucket >= 0; bucket--) {
            for (node = field_802D0E40[bucket].next; node != 0; node = node->next)
                draw_scale_node_rgb(node);
        }
    }
    for (bucket = DRAW_BUCKET_MASK; bucket >= 0; bucket--) {
        for (node = field_802D0E40[bucket].next; node != 0; node = node->next)
            field_8009F708[node->kind](node);
    }
}
