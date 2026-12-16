#include "action_calls.h"
typedef struct { byte pad[0x44]; int field44; } Rec44;
extern Rec44 *field_802ECD70;
extern byte *field_802C1AB8;
extern int func_800343E8(void);
extern int func_800672B0(void);
extern void func_80067BF4(void);
extern void func_80028794(int);
extern void func_80067CD0(byte *, int);

void func_8006DC18(void)
{
    Controller *c;
    if (g_current_controller->action == 0x305 && (func_800343E8() & 0xFFFF) == 0x8000) {
        func_80067CD0(field_802C1AB8, 2);
        field_802ECD70->field44 = 6;
        func_80067BF4();
    }
    c = g_current_controller;
    if (c->action != 0x303) {
        field_802ECD70->field44 = 0;
        c->action = 0x303;
        func_80067CD0(field_802C1AB8, 0);
    } else {
        func_800672B0();
        func_80028794(4);
    }
}
