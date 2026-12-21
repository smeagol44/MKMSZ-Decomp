#include "actors.h"
extern void controller_remove_masked(u16 type, u16 mask);
extern void install_action(Controller *p, Process entry);
void func_8002E00C(Process entry)
{
    Controller *o = g_current_controller->field640;
    if (o->type == 1) controller_remove_masked(0x300, 0xFFFF);
    else controller_remove_masked(0x301, 0xFFFF);
    install_action(o, entry);
    o->field6BE |= 4;
}
