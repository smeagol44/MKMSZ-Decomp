#include "actors.h"
extern void controller_exit_current(void);
extern void func_80049D14(u16 mode, Process entry);
extern int func_80049E60(u16 x, u16 y, u16 *list);

typedef struct TriggerRecord {
    u16 x, y;
    u32 kind;
    u16 (*test)(void);
    Process entry;
    u16 list[14];
} TriggerRecord;

void func_8004A0E0(TriggerRecord *r)
{
    while (r->x != 0) {
        if ((u16)func_80049E60(r->x, r->y, r->list) == 0x8000) {
            if (r->test && r->test() == 0x4000)
                controller_exit_current();
            switch (r->kind) {
            case 0:
                func_80049D14(0, r->entry);
                break;
            case 1:
                func_80049D14(1, r->entry);
                break;
            case 3: case 5: case 7:
                break;
            }
        }
        r++;
    }
    controller_exit_current();
}
