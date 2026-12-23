#include "action_trigger.h"
extern int combo_match_history(u16 x, u16 y, u16 *list);

void combo_scan_records(TriggerRecord *r)
{
    while (r->mask0 != 0) {
        if ((u16)combo_match_history(r->mask0, r->mask1, r->list) == 0x8000) {
            if (r->test && r->test() == 0x4000)
                controller_exit_current();
            switch (r->kind) {
            case 0:
                input_install_owner_action(0, r->entry);
                break;
            case 1:
                input_install_owner_action(1, r->entry);
                break;
            case 3: case 5: case 7:
                break;
            }
        }
        r++;
    }
    controller_exit_current();
}
