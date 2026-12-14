#include "action_calls.h"
extern u32 lives;
extern short field_801AE47C;
extern u16 field_802ECCC6, field_800A5FA0;
extern int field_801AF414;
extern void func_8007EF30(int);

int func_80071F60(void)
{
    Controller *player = g_player_controller;
    u16 value = player->field654 + 83;
    player->field654 = value;
    if (value > 166) player->field654 = 166;
    return 1;
}

int func_80071F94(void)
{
    g_player_controller->field654 = 166;
    return 1;
}

int func_80071FAC(void)
{
    Controller *player = g_player_controller;
    player->field654 = 166;
    player->field656 = 166;
    player->field658 = 166;
    return 1;
}

int func_80071FCC(void)
{
    lives++;
    return 1;
}

/* The three groups have distinct table slots even where bodies coincide. */
extern u16 field_800C2406;
extern u32 field_802C0D54;

int func_800720F0(void)
{
    if (field_800C2406 & 1) {
        field_802C0D54 |= 1;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_8007213C(void)
{
    if (field_800C2406 & 2) {
        field_802C0D54 |= 2;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_80072188(void)
{
    if (field_800C2406 & 4) {
        field_802C0D54 |= 4;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_800721D4(void)
{
    if (field_800C2406 & 1) {
        field_802C0D54 |= 1;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_80072220(void)
{
    if (field_800C2406 & 2) {
        field_802C0D54 |= 2;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_8007226C(void)
{
    if (field_800C2406 & 4) {
        field_802C0D54 |= 4;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_800722B8(void)
{
    if (field_800C2406 & 1) {
        field_802C0D54 |= 1;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_80072304(void)
{
    if (field_800C2406 & 2) {
        field_802C0D54 |= 2;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_80072350(void)
{
    if (field_800C2406 & 4) {
        field_802C0D54 |= 4;
        func_8007EF30(field_801AF414);
    }
    return 0;
}

int func_800724DC(void)
{
    field_801AE47C++;
    field_802ECCC6 |= 8;
    field_800A5FA0 |= 8;
    func_8007EF30(field_801AF414);
    return 0;
}

int func_800726D0(void)
{
    field_802ECCC6 |= 2;
    field_800A5FA0 |= 2;
    g_player_controller->field6BC |= 0x2000;
    return 1;
}

int func_80072770(void)
{
    field_802ECCC6 |= 4;
    field_800A5FA0 |= 4;
    g_player_controller->field6BC |= 0x4000;
    return 1;
}
