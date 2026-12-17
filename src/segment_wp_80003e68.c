#include "action_calls.h"
#include "restart.h"
extern void func_80004190(void);
extern void func_80004288(void);
extern void func_80004390(void);
extern void func_800045A8(void);
extern void func_80007C70(void);

#define DISTANCE(a, b) ((a) - (b) < 0 ? (b) - (a) : (a) - (b))

void func_80003E68(void)
{
    int y;

    g_current_controller->saved_entry = func_80003E68;
    if (g_player_controller->field6BC & 0x1000) func_80005D74();
    if (!g_player_controller->field654) func_80005D74();
    if ((g_current_controller->field6BC & 0x400) &&
        g_current_controller->field6D2 != g_player_controller->field6D2) {
        func_80005D74();
    }
    y = g_current_controller->actor->y;
    if (DISTANCE(y, g_player_controller->actor->y) > 0x6E00) func_80005D74();
    func_80007C70();
    g_current_controller->args[1] =
        DISTANCE((g_current_controller->actor->x >> 8), (g_player_controller->actor->x >> 8));
    if (g_current_controller->args[1] < 120U) { RESUME_WITH_TARGET(func_800045A8); }
    if (g_current_controller->args[1] < 140U) { RESUME_WITH_TARGET(func_80004390); }
    if (g_current_controller->args[1] < 300U) { RESUME_WITH_TARGET(func_80004288); }
    RESUME_WITH_TARGET(func_80004190);
}
