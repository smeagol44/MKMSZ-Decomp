#include "actors.h"
extern Controller controller_sentinel;
Controller *find_projectile_controller(void)
{
    Controller *c;
    g_current_controller->records = (struct Pickup *)0x700;
    for (c = controller_sentinel.next; c; c = c->next) {
        if ((c->type & 0xFF00) == 0x700)
            break;
    }
    return c;
}
