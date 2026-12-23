#include "action_calls.h"

extern int player_floor_test(void), func_80008740(void), func_800349C0(void);
extern int fighter_wall_ahead(Controller *, int, int);
extern void player_somersault_kick(void), func_800405CC(void), enemy_grab_and_throw(void);
extern void enemy_ground_pound(void), enemy_pulse_attack(void), func_80049434(void);
extern void func_80049940(void), func_80049AA8(void);

void func_8000B7E8(void)
{
    if (g_current_controller->trait_flags & 0x10) enemy_end_action();
    player_somersault_kick();
    enemy_end_action();
}

void func_8000C058(void)
{
    if (fighter_wall_ahead(g_current_controller, 300, 0) == 0x8000) enemy_end_action();
    if (player_floor_test() == 0x4000) func_800405CC();
    enemy_end_action();
}

void func_8000C5B8(void)
{
    if (fighter_wall_ahead(g_current_controller, 260, 0) == 0x4000) enemy_grab_and_throw();
    enemy_end_action();
}

void func_8000C958(void)
{
    if (player_floor_test() == 0x4000) enemy_ground_pound();
    enemy_end_action();
}

void func_8000CCFC(void)
{
    if ((u16)func_80008740() == 0x4000) enemy_pulse_attack();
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
