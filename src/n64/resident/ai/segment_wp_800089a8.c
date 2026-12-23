#include "actors.h"
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern int decision_test_player_special_class(void);
int decision_test_no_special_or_near_150(void)
{
    int a, b;
    if ((u16)decision_test_player_special_class() == 0x4000) return 0x8000;
    a = g_current_controller->actor->x >> 8;
    b = g_player_controller->actor->x >> 8;
    if (((a - b) < 0 ? (b - a) : (a - b)) < 0x96) return 0x8000;
    return 0x4000;
}
