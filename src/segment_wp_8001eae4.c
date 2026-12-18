#include "draw_queue.h"
extern DrawNode *field_802C1BB8;
extern int field_802E8234;

void func_8001EAE4(int key)
{
    DrawNode *p;
    int found = 0;
    if (field_802E8234 < 999) {
        key &= 0x3FF;
        p = &field_802D0E40[key];
        while (p->next) {
            if (p->next->texture == ((volatile DrawNode *)field_802C1BB8)->texture) {
                found = 1;
                break;
            }
            p = p->next;
        }
        if (!found) p = &field_802D0E40[key];
        field_802C1BB8->next = p->next;
        p->next = field_802C1BB8;
        field_802C1BB8++;
        field_802E8234++;
    }
}
