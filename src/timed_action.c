#include "action_trigger.h"

void timed_action(u16 kind, Process entry, u16 *timestamp, u16 limit)
{
    if (func_8004AA28(timestamp, g_current_controller->actor) > limit) {
        if (kind >= 8)
            kind = 0;
        switch (kind) {
        case 0:
            func_80049D14(0, entry);
            break;
        case 1:
            func_80049D14(1, entry);
            break;
        case 3: case 5: case 7:
            break;
        }
    }
}
