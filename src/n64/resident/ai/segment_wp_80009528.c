#include "actors.h"
extern int func_80008650(void);

int func_80009528(void)
{
    if (func_80008650() < 0) return 0x4000;
    if (g_current_controller->opponent->floor_y - (short)(g_current_controller->opponent_actor->y >> 16) >= 0x6A) return 0x4000;
    return 0x8000;
}
