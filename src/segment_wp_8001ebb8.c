#include "actors.h"
typedef struct Node {
    struct Node *next;
    byte pad4[0x46];
    u16 field4A;
    byte pad4C[0xC];
} Node;
extern Node *field_802C1BB8;
extern Node field_802D0E40[];
extern int field_802E8234;

void func_8001EBB8(int key)
{
    Node *p;
    if (field_802E8234 < 999) {
        key &= 0x3FF;
        p = &field_802D0E40[key];
        field_802C1BB8->next = p->next;
        p->next = field_802C1BB8;
        field_802C1BB8++;
        field_802E8234++;
    }
}
