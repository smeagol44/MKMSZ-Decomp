#include "draw_queue.h"
extern DrawNode *field_802C1BB8;
extern int field_802E8234;

void func_8001EBB8(int key)
{
    DrawNode *p;
    if (field_802E8234 < 999) {
        key &= 0x3FF;
        p = &field_802D0E40[key];
        field_802C1BB8->next = p->next;
        p->next = field_802C1BB8;
        field_802C1BB8++;
        field_802E8234++;
    }
}
