#include "draw_queue.h"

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
