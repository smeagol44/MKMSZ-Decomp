#include "action_trigger.h"
extern int func_80049E60(u16 x, u16 y, u16 *list);

void func_8004A0E0(TriggerRecord *r)
{
    while (r->mask0 != 0) {
        if ((u16)func_80049E60(r->mask0, r->mask1, r->list) == 0x8000) {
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
