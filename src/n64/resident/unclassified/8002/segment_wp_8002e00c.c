#include "actors.h"
extern void controller_remove_masked(u16 type, u16 mask);
extern void install_action(Controller *p, Process entry);
void fighter_interrupt_opponent_input(Process entry)
{
    Controller *o = g_current_controller->opponent;
    if (o->type == 1) controller_remove_masked(0x300, 0xFFFF);
    else controller_remove_masked(0x301, 0xFFFF);
    install_action(o, entry);
    o->control_flags |= 4;
}
