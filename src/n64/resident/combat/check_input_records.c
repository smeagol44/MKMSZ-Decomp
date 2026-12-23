#include "action_trigger.h"

void check_input_records(u16 who, TriggerRecord *r)
{
    u16 side = who;
    while (r->mask0 != 0) {
        u16 mask = r->mask0;
        if (who) mask = r->mask1;
        if ((u16)combo_match_side_input(side, mask, r->list) == 0x8000) {
            if (r->test && r->test() == 0x4000)
                controller_exit_current();
            r->entry();
            break;
        }
        r++;
    }
}
