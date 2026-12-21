#include "actors.h"
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern int func_8000A8BC(void);
int func_800089A8(void)
{
    int a, b;
    if ((u16)func_8000A8BC() == 0x4000) return 0x8000;
    a = g_current_controller->actor->x >> 8;
    b = g_player_controller->actor->x >> 8;
    if (((a - b) < 0 ? (b - a) : (a - b)) < 0x96) return 0x8000;
    return 0x4000;
}
