#include "actors.h"
typedef struct Node {
    struct Node *next;
    byte pad4[0x44];
    u16 field48;
    u16 field4A;
    byte pad4C[0xC];
} Node;
extern Node field_802D0E40[];
extern u16 field_800C1F80[];
extern void (*field_8009F708[])(Node *);
extern void func_8001D754(void *);

void func_8001EC20(void)
{
    Node *p;
    int i;

    if (field_800C1F80[0] != 0x80) {
        for (i = 0x3FF; i >= 0; i--) {
            for (p = field_802D0E40[i].next; p != 0; p = p->next)
                func_8001D754(p);
        }
    }
    for (i = 0x3FF; i >= 0; i--) {
        for (p = field_802D0E40[i].next; p != 0; p = p->next)
            field_8009F708[p->field48](p);
    }
}
