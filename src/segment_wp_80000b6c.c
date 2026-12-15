#include "actors.h"
typedef struct { int active; int pad[4]; } Slot20;
extern void func_800011C4(void);
extern void func_800011F0(void *task);
extern int func_8008A800(void *);
extern void *D_8009A53C;
extern byte D_8009A548[];
extern short D_800BF35E;
extern volatile short D_800C11E8;
extern volatile int D_800EEC24;
extern volatile Slot20 field_802C1B44[];

void func_80000B6C(void)
{
    if (D_8009A53C != 0) {
        if (D_800BF35E != 0) {
            D_8009A53C = 0;
        } else {
            if (func_8008A800(D_8009A548) == 0) {
                D_800C11E8 = 0;
                field_802C1B44[D_800EEC24].active = 1;
                D_800EEC24 = -1;
            }
            func_800011F0(D_8009A53C);
            D_800BF35E = 1;
            return;
        }
    } else {
        field_802C1B44[D_800EEC24].active = 1;
        D_800EEC24 = -1;
    }
    func_800011C4();
}
