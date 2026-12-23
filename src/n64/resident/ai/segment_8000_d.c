#include "action_calls.h"
#include "restart.h"
extern void func_80005430(void);
extern void enemy_run_random_action(u32);
extern u32 field_800A32B4[];
extern void func_8000583C(void);
extern u32 field_800A34C8[];
extern int enemy_advance_until_near(short *, int);
extern u32 field_800A3AF4[];
extern u32 field_800A3E98[];
extern void enemy_approach(void);
extern void func_80005410(void);
extern void func_80059690(int);
extern short field_800A310C[];
extern void func_800058D0(void);
extern int enemy_floor_ahead(int, int);
extern void func_800066C4(void);
extern int func_800086E4(int);
extern void enemy_poll_until_yes(int, Process);
extern void func_80006B54(void);
extern void func_8000A3B4(void);
extern u32 field_8009A640;
extern u32 field_802C0CE8;
extern void enemy_play_vanish(void);
extern int fighter_wall_ahead(Controller *, int, int);
extern void throw_run_by_kind(void);
extern int player_floor_test(void);
extern int throw_find_target(Actor *, int);
extern int controller_opponent_side(Controller *);
extern void enemy_teleport_dive(void);
extern void actor_wall_distances(Actor *, int *, int *);

void enemy_band_far(void)
{
    u32 temp_s0;

    if (g_player_controller->trait_flags & 0x1000) {
        enemy_idle_random();
    }
    temp_s0 = field_800A32B4[g_current_controller->actor->kind];
    if ((enemy_engage_chance() & 0xFFFF) == 0x4000) {
        enemy_run_random_action(temp_s0);
        return;
    }
    RESUME_WITH_TARGET(func_80005430);
}

void enemy_band_mid(void)
{
    u32 temp_s0;

    if (g_player_controller->trait_flags & 0x1000) {
        enemy_idle_random();
    }
    temp_s0 = field_800A34C8[g_current_controller->actor->kind];
    if (((enemy_engage_chance() & 0xFFFF) == 0x4000) || (g_current_controller->trait_flags & 0x10)) {
        enemy_run_random_action(temp_s0);
        return;
    }
    RESUME_WITH_TARGET(func_8000583C);
}

void func_80004784(void)
{
    short value;
    u32 temp_s0;

    value = 0x30;
    temp_s0 = field_800A3AF4[g_current_controller->actor->kind];
    if ((enemy_advance_until_near(&value, 0x50) & 0xFFFF) == 2) {
        enemy_end_action();
        return;
    }
    enemy_run_random_action(temp_s0);
}

void func_8000534C(void)
{
    enemy_run_random_action(field_800A3E98[g_current_controller->actor->kind]);
}

void func_8000538C(void)
{
    short temp_a0;

    if ((difficulty + g_current_controller->difficulty_bias) < 3) {
        func_80005410();
    }
    temp_a0 = field_800A310C[g_current_controller->actor->kind];
    g_current_controller->arg0 = (int) temp_a0;
    if (temp_a0 < 0) {
        enemy_approach();
        return;
    }
    func_80059690(temp_a0 & 0xFFFF);
}

void func_8000583C(void)
{
    if (g_current_controller->trait_flags & 0x10) {
        enemy_end_action();
    }
    if (g_current_controller->actor->render & 0x100) {
        enemy_end_action();
    }
    if (enemy_floor_ahead(-(int) g_current_controller->field6A0, 0xA0) == 0) {
        enemy_end_action();
    }
    func_800058D0();
    enemy_end_action();
}

void func_8000667C(void)
{
    u16 value;

    value = 0x40;
    enemy_advance_until_near(&value, 0x46);
    if ((u16) value == 0) {
        enemy_end_action();
    }
    func_800066C4();
}

int func_800086C4(void)
{
    return func_800086E4(0x4B) & 0xFFFF;
}

void func_8000A308(void)
{
    short value;

    value = 0x30;
    enemy_advance_until_near(&value, 0x39);
    enemy_poll_until_yes(0x30, func_8000A3B4);
    RESUME_WITH_TARGET(func_80006B54);
}

void func_8000BE7C(void)
{
    if ((int) (field_802C0CE8 - field_8009A640) < 0xC8) {
        enemy_end_action();
    }
    field_8009A640 = field_802C0CE8;
    enemy_play_vanish();
    enemy_end_action();
}

void func_8000BF78(void)
{
    int temp_v0;

    temp_v0 = player_floor_test();
    if ((temp_v0 == 0x4000) && ((throw_find_target(g_current_controller->actor, 0x50) & 0xFFFF) == 0x8000) && (fighter_wall_ahead(g_current_controller, 0x104, 0) == temp_v0)) {
        field_802C194C = g_player_controller;
        throw_run_by_kind();
    }
    enemy_end_action();
}

void func_8000C354(void)
{
    int value1;
    int value2;
    int temp_v1;

    actor_wall_distances(g_current_controller->actor, &value1, &value2);
    if (controller_opponent_side(g_current_controller) == 0x4000) {
        temp_v1 = value1;
        value1 = value2;
        value2 = temp_v1;
    }
    if ((value1 >= 0x141) && (value2 >= 0x227)) {
        enemy_teleport_dive();
    }
    enemy_end_action();
}
