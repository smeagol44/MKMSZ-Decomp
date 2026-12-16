#include "actors.h"
extern void func_80028564(void);
extern int func_8002B690(Actor *);
extern void install_action(Controller *p, Process entry);
void func_80049D14(u16 mode, Process entry)
{
    Controller *c;
    u16 r;
    switch (mode) {
    case 0:
        c = g_current_controller;
        g_current_controller = c->field68C;
        r = func_8002B690(g_current_controller->actor);
        if (g_current_controller->actor == player_actor)
            { int m; r = g_player_controller->field6B2; r |= g_player_controller->field6B0; m = -((g_player_controller->field69C & 0x100) == 0); r &= m; }
        g_current_controller = c;
        if (r)
            func_80028564();
        break;
    case 1:
        c = g_current_controller->field68C;
        if (c->field6BE & 0x1C)
            func_80028564();
        break;
    }
    install_action(g_current_controller->field68C, entry);
    func_80028564();
}
