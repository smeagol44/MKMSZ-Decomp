typedef unsigned short u16;
typedef unsigned char byte;
typedef struct Node {
    struct Node *next;
    byte pad4[0x46];
    u16 field4A;
    byte pad4C[0xC];
} Node;

extern Node *field_802C1BB8;
extern Node field_802D0E40[];
extern int field_802E8234;

void func_80017E80(int key)
{
    Node *p;
    int found = 0;
    if (field_802E8234 < 999) {
        key &= 0x3FF;
        p = &field_802D0E40[key];
        while (p->next) {
            if (p->next->field4A == ((volatile Node *)field_802C1BB8)->field4A) {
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
