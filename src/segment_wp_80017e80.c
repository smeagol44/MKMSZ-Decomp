#include "draw_queue.h"

DrawNode *draw_current_node(void)
{
    return field_802C1BB8;
}

void draw_insert_by_texture(int key)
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
