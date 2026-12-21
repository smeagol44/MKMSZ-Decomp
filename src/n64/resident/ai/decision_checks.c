#include "action_calls.h"

extern int player_floor_test(void), func_80008740(void), func_800349C0(void);
extern int func_80052810(Controller *, int, int);
extern void func_80033CC8(void), func_800405CC(void), func_8003CFF4(void);
extern void func_80043A20(void), func_80046318(void), func_80049434(void);
extern void func_80049940(void), func_80049AA8(void);

void func_8000B7E8(void)
{
    if (g_current_controller->field6BC & 0x10) enemy_end_action();
    func_80033CC8();
    enemy_end_action();
}

void func_8000C058(void)
{
    if (func_80052810(g_current_controller, 300, 0) == 0x8000) enemy_end_action();
    if (player_floor_test() == 0x4000) func_800405CC();
    enemy_end_action();
}

void func_8000C5B8(void)
{
    if (func_80052810(g_current_controller, 260, 0) == 0x4000) func_8003CFF4();
    enemy_end_action();
}

void func_8000C958(void)
{
    if (player_floor_test() == 0x4000) func_80043A20();
    enemy_end_action();
}

void func_8000CCFC(void)
{
    if ((u16)func_80008740() == 0x4000) func_80046318();
    enemy_end_action();
}

void func_8000CF94(void)
{
    int state = (u16)func_800349C0();
    if (state == 0x4000 && player_floor_test() == state) func_80049434();
    enemy_end_action();
}

void func_8000CFE8(void)
{
    if (player_floor_test() == 0x4000) func_80049940();
    enemy_end_action();
}

void func_8000D024(void)
{
    int state = (u16)func_800349C0();
    if (state == 0x4000 && player_floor_test() == state) func_80049AA8();
    enemy_end_action();
}
