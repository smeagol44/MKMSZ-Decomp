#include "action_trigger.h"

void timed_action(u16 kind, Process entry, u16 *timestamp, u16 limit)
{
    if (combat_frames_since(timestamp, g_current_controller->actor) > limit) {
        if (kind >= 8)
            kind = 0;
        switch (kind) {
        case 0:
            input_install_owner_action(0, entry);
            break;
        case 1:
            input_install_owner_action(1, entry);
            break;
        case 3: case 5: case 7:
            break;
        }
    }
}
