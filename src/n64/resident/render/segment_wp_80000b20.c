#include "actors.h"
extern int osRecvMesg(void *, void *, int);
extern byte field_801AE420[];
extern void (*field_800B43C0)(void);
void display_timer_thread(void *unused) {
    for (;;) {
        osRecvMesg(field_801AE420, 0, 1);
        if (field_800B43C0) field_800B43C0();
    }
}
