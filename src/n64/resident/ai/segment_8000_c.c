/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "restart.h"
extern void enemy_start_kind_cameras(void);
extern void func_8007CB84(Process *, ...);
extern u32 saved_entry_count;
extern void func_80003A3C();
extern void func_80003ACC();
extern void enemy_apply_kind_traits(void);
extern void enemy_decide();
extern void func_8000567C();
extern void func_8000B56C(void);
extern void func_800065A8(void);
extern void func_80006F58(void);
extern int func_800349C0(void);
extern int player_floor_test(void);
extern void player_punch_combo(void);
extern void player_kick_combo(void);
extern void func_80004F78(void);
extern int enemy_level_chance(u32 *);
extern void func_800082B4(void);
extern int decision_test_player_approaching(void);
extern void func_80008EC4(void);
extern u32 field_8009A728;
extern u16 field_802E824A;
extern void func_80005430(void);
extern void enemy_step_back_until(int, int *);
extern void func_80009528(void);
extern void enemy_react_by_repetition(u16, u32 *);
extern void func_8000CECC(void);
extern u32 field_8009A7BC;
extern u32 field_8009A7C4;
extern void enemy_poll_until_yes(int, Process);
extern void func_80006854(void);
extern void func_8000A08C();
extern void func_80008920();
extern void func_80007A4C(int);
extern void func_800080A4(void);
extern void func_8000C628(void);
extern void func_80004E20(void);
extern void func_80043A10(void);
extern void enemy_pursue(void);
extern void func_800439D8(void);
extern void func_800439E0(void);
extern void func_8000CD3C(void);
extern void func_80045E88(void);

void func_800039AC(void)
{

    enemy_start_kind_cameras();
    RESUME(func_80003A3C);
}

void func_80003A3C(void)
{

    enemy_apply_kind_traits();
    RESUME(func_80003ACC);
}

void func_80003ACC(void)
{

    RESUME(enemy_decide);
}

void func_800055F4(void)
{

    g_current_controller->args[7] = 0;
    RESUME(func_8000567C);
}

void func_8000567C(void)
{

    fighter_vertical_jump(g_current_controller->args[7]);
    RESUME_WITH_TARGET(func_8000B56C);
}

void func_80006464(void)
{

    if (player_floor_test() == 0x8000) {
        RESUME_WITH_TARGET(func_80006F58);
    }
    if (((func_800349C0() & 0xFFFF) == 0x8000) && !(g_current_controller->field6BC & 0x20)) {
        RESUME_WITH_TARGET(func_800065A8);
    }
    player_punch_combo();
    enemy_end_action();
}

void func_800065A8(void)
{

    if (player_floor_test() == 0x8000) {
        RESUME(func_80006F58);
    }
    player_kick_combo();
    enemy_end_action();
}

void func_80008CB0(void)
{
    int temp_a0;
    int temp_a0_2;
    int temp_v0;
    int temp_v0_3;
    int temp_v1;
    int temp_v1_3;

    if (((difficulty != 0) && ((u16) field_802E824A >= 0xBU)) || ((enemy_level_chance(&field_8009A728) & 0xFFFF) != 0x4000)) {
        if ((decision_test_player_approaching() & 0xFFFF) == 0x8000) {
            func_80008EC4();
        } else if (g_current_controller->field6BC & 0x10) {
            temp_v1 = (int) g_current_controller->actor->x >> 8;
            temp_a0 = (int) g_player_controller->actor->x >> 8;
            temp_v0 = temp_v1 - temp_a0;
            if (temp_v0 >= 0) {
                if (temp_v0 < 0x82) {
                    goto block_10;
                }
            } else if ((temp_a0 - temp_v1) < 0x82) {
block_10:
                RESUME_WITH_TARGET(func_800082B4);
            }
        } else {
            temp_v1_3 = (int) g_current_controller->actor->x >> 8;
            temp_a0_2 = (int) g_player_controller->actor->x >> 8;
            temp_v0_3 = temp_v1_3 - temp_a0_2;
            if (temp_v0_3 >= 0) {
                if (temp_v0_3 < 0x56) {
                    goto block_17;
                }
            } else if ((temp_a0_2 - temp_v1_3) < 0x56) {
block_17:
                func_80004F78();
            }
        }
    }
    g_current_controller->args[6] = (u32) g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void func_80009490(void)
{

    enemy_step_back_until(0x40, &func_80009528);
    RESUME_WITH_TARGET(func_80005430);
}

void func_80009644(void)
{
    int temp_a0;
    int temp_a1;
    int temp_v1;

    if ((g_current_controller->actor->field78 == 0x1B) && ((enemy_level_chance(&field_8009A728) & 0xFFFF) == 0x8000)) {
        temp_a1 = g_current_controller->actor->x;
        temp_v1 = g_player_controller->actor->x;
        temp_a0 = temp_a1 - temp_v1;
        if (temp_a0 >= 0) {
            if (temp_a0 > 0x12C00) {
                goto block_6;
            }
        } else if ((temp_v1 - temp_a1) > 0x12C00) {
block_6:
            RESUME_WITH_TARGET(func_8000CECC);
        }
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7BC);
}

void func_80009780(void)
{
    int temp_a0;
    int temp_a1;
    int temp_v1;

    if ((g_current_controller->actor->field78 == 0x1B) && ((enemy_level_chance(&field_8009A728) & 0xFFFF) == 0x8000)) {
        temp_a1 = g_current_controller->actor->x;
        temp_v1 = g_player_controller->actor->x;
        temp_a0 = temp_a1 - temp_v1;
        if (temp_a0 >= 0) {
            if (temp_a0 > 0x12C00) {
                goto block_6;
            }
        } else if ((temp_v1 - temp_a1) > 0x12C00) {
block_6:
            RESUME_WITH_TARGET(func_8000CECC);
        }
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7C4);
}

void func_80009FBC(void)
{

    controller_wait(6);
    enemy_poll_until_yes(0x20, func_8000A08C);
    RESUME_WITH_TARGET(func_80006854);
}

void func_8000A454(void)
{

    if ((decision_test_player_approaching() & 0xFFFF) == 0x4000) {
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_poll_until_yes(0x30, func_80008920);
    RESUME_WITH_TARGET(enemy_block);
}

void func_8000A964(void)
{

    if ((u32) (g_current_controller->actor->field78 - 0x15) < 4U) {
        func_8000C628();
    }
    if (!(g_current_controller->field6BC & 8)) {
        func_80007FF4();
    } else {
        RESUME_WITH_TARGET(enemy_block);
    }
    func_80007A4C(0x80);
    func_8000814C();
    func_800080A4();
    enemy_end_action();
}

void func_8000C2C4(void)
{

    func_80043A10();
    RESUME(func_80004E20);
}

void func_8000C478(void)
{

    func_800439D8();
    RESUME(enemy_pursue);
}

void func_8000C508(void)
{

    func_800439E0();
    RESUME(func_80004E20);
}

void func_8000CDC0(void)
{

    func_80045E88();
    if (g_player_controller->action == 0x61E) {
        if (difficulty >= 7) {
            fighter_vertical_jump((u32) func_8000CD3C);
            enemy_end_action();
        } else {
            RESUME_WITH_TARGET(enemy_pursue);
        }
    }
    enemy_end_action();
}
