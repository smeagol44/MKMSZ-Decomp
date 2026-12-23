#include "actors.h"
#include "motion_status.h"
extern void controller_exit_current(void);
extern void install_action(Controller *p, Process entry);
void input_install_owner_action(u16 mode, Process entry)
{
    Controller *c;
    u16 r;
    switch (mode) {
    case 0:
        c = g_current_controller;
        g_current_controller = c->field68C;
        r = controller_motion_status(g_current_controller->actor);
        if (g_current_controller->actor == player_actor)
            { int m; r = g_player_controller->airborne_ticks; r |= g_player_controller->rope_attached; m = -((g_player_controller->field69C & 0x100) == 0); r &= m; }
        g_current_controller = c;
        if (r)
            controller_exit_current();
        break;
    case 1:
        c = g_current_controller->field68C;
        if (c->control_flags & 0x1C)
            controller_exit_current();
        break;
    }
    install_action(g_current_controller->field68C, entry);
    controller_exit_current();
}
