#include "actors.h"
#include "restart.h"
extern void controller_wait(int);
extern void func_80053028(int, int, int, int);
extern void fighter_fall_and_recover(void);

void wind_player_held_by_boss(void)
{
    Controller *partner = g_current_controller->field640;
    func_80053028(0, 0, 1, 0);
    for (;;) {
        if (partner->action == 0x610) RESUME(fighter_fall_and_recover);
        controller_wait(1);
    }
}
