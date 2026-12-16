#include "actors.h"
extern Controller *func_80009D64(void);

int func_8000A134(void)
{
    Controller *c = func_80009D64();
    Actor *a;
    u16 *in;
    if (!c) return 10000;
    a = c->actor;
    in = c->input;
    g_current_controller->args[1] = a->x;
    g_current_controller->args[0] = in[0] << 8;
    g_current_controller->args[2] = in[2] << 8;
    if (a->render & 0x10) {
        g_current_controller->args[0] = -g_current_controller->args[0];
        g_current_controller->args[2] = -g_current_controller->args[2];
    }
    g_current_controller->args[1] += g_current_controller->args[0];
    return g_current_controller->args[1] += g_current_controller->args[2];
}
