#include "draw_queue.h"
extern u16 field_800C1F80[];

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
