#include "actors.h"
typedef struct Region {
    char pad0[0x18];
    int frame[8];
    short pad38;
    short count;
    int *frames;
    int pad40;
    int index;
} Region;
extern Region *field_80111FF8;
extern Controller *g_current_controller;
extern void func_80028564(void);
extern void controller_wait(int ticks);
void func_800380EC(void) {
    volatile int id;
    volatile int count;
    volatile int i;
    int *src;
    Region *r;
    id = g_current_controller->args[6];
    count = field_80111FF8[id].count;
    if (count < 2) func_80028564();
    for (;;) {
        for (i = 1; i < count; i++) {
            src = field_80111FF8[id].frames + i * 8;
            r = &field_80111FF8[id];
            r->frame[0] = *src++;
            r->frame[1] = *src++;
            r->frame[2] = *src++;
            r->frame[3] = *src++;
            r->frame[4] = *src++;
            r->frame[5] = *src++;
            r->frame[6] = *src;
            r->frame[7] = src[1];
            controller_wait(2);
        }
    }
}
