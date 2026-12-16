#include "actors.h"
extern int func_8000A134(void);

int func_8000A08C(void)
{
    if (((func_8000A134() - g_current_controller->actor->x) < 0
             ? (g_current_controller->actor->x - func_8000A134())
             : (func_8000A134() - g_current_controller->actor->x)) > 0x1A400)
        return 0x4000;
    return 0x8000;
}
