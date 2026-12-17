#include "actors.h"
extern int osRecvMesg(void *, void *, int);
extern byte field_802C1970[];
extern void func_80000B6C(void), func_80000C5C(void), func_80000E24(void);
extern void func_80000F4C(void), func_800010B8(void);
void func_80000A70(void *arg) {
    int msg;
    for (;;) {
        osRecvMesg(field_802C1970, &msg, 1);
        switch (msg) {
        case 1: func_80000B6C(); break;
        case 2: func_80000C5C(); break;
        case 3: func_80000E24(); break;
        case 4: func_80000F4C(); break;
        case 5: func_800010B8(); break;
        }
    }
}
