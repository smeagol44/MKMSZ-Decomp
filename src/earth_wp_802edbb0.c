#include "actors.h"
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern signed char func_80064FA4(void);
extern void func_80064EC8(int, int, signed char, void *);
extern int wess_tag_status(int);
extern void wess_queue_tag_update(int value, void *record);

typedef struct {
    int field0;
    byte field4, field5;
    byte pad6[0x12];
} Record;

void func_802EDBB0(void)
{
    Record rec;

    rec.field0 = 0;
    func_80064EC8(0xD8, 0x21, func_80064FA4(), &rec);
    while (wess_tag_status(0x21) == 3) {
        rec.field5 = func_80064FA4();
        wess_queue_tag_update(0x21, &rec);
        controller_wait(2);
    }
    controller_exit_current();
}
