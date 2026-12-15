#include "action_calls.h"
#include "restart.h"
extern void func_80005430(void);
extern void func_80007914(u32);
extern u32 field_800A32B4[];
extern void func_8000583C(void);
extern u32 field_800A34C8[];
extern int func_80004800(short *, int);
extern u32 field_800A3AF4[];
extern u32 field_800A3E98[];
extern void func_80004E4C(void);
extern void func_80005410(void);
extern void func_80059690(int);
extern short field_800A310C[];
extern void func_800058D0(void);
extern int func_8000BA60(int, int);
extern void func_800066C4(void);
extern int func_800086E4(int);
extern void func_80005F1C(int, Process);
extern void func_80006B54(void);
extern void func_8000A3B4(void);
extern u32 field_8009A640;
extern u32 field_802C0CE8;
extern void func_8003E2B4(void);
extern int func_80052810(Controller *, int, int);
extern void func_8005AA28(void);
extern int player_floor_test(void);
extern int func_8002E538(Actor *, int);
extern int func_80031DDC(Controller *);
extern void func_80041ABC(void);
extern void func_80034C8C(Actor *, int *, int *);

void func_80004190(void)
{
    u32 temp_s0;

    if (g_player_controller->field6BC & 0x1000) {
        func_80005D74();
    }
    temp_s0 = field_800A32B4[g_current_controller->actor->field78];
    if ((func_80004744() & 0xFFFF) == 0x4000) {
        func_80007914(temp_s0);
        return;
    }
    RESUME_WITH_TARGET(func_80005430);
}

void func_80004288(void)
{
    u32 temp_s0;

    if (g_player_controller->field6BC & 0x1000) {
        func_80005D74();
    }
    temp_s0 = field_800A34C8[g_current_controller->actor->field78];
    if (((func_80004744() & 0xFFFF) == 0x4000) || (g_current_controller->field6BC & 0x10)) {
        func_80007914(temp_s0);
        return;
    }
    RESUME_WITH_TARGET(func_8000583C);
}

void func_80004784(void)
{
    short value;
    u32 temp_s0;

    value = 0x30;
    temp_s0 = field_800A3AF4[g_current_controller->actor->field78];
    if ((func_80004800(&value, 0x50) & 0xFFFF) == 2) {
        func_8000B830();
        return;
    }
    func_80007914(temp_s0);
}

void func_8000534C(void)
{
    func_80007914(field_800A3E98[g_current_controller->actor->field78]);
}

void func_8000538C(void)
{
    short temp_a0;

    if ((difficulty + g_current_controller->field6D0) < 3) {
        func_80005410();
    }
    temp_a0 = field_800A310C[g_current_controller->actor->field78];
    g_current_controller->arg0 = (int) temp_a0;
    if (temp_a0 < 0) {
        func_80004E4C();
        return;
    }
    func_80059690(temp_a0 & 0xFFFF);
}

void func_8000583C(void)
{
    if (g_current_controller->field6BC & 0x10) {
        func_8000B830();
    }
    if (g_current_controller->actor->render & 0x100) {
        func_8000B830();
    }
    if (func_8000BA60(-(int) g_current_controller->field6A0, 0xA0) == 0) {
        func_8000B830();
    }
    func_800058D0();
    func_8000B830();
}

void func_8000667C(void)
{
    u16 value;

    value = 0x40;
    func_80004800(&value, 0x46);
    if ((u16) value == 0) {
        func_8000B830();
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
    func_80004800(&value, 0x39);
    func_80005F1C(0x30, func_8000A3B4);
    RESUME_WITH_TARGET(func_80006B54);
}

void func_8000BE7C(void)
{
    if ((int) (field_802C0CE8 - field_8009A640) < 0xC8) {
        func_8000B830();
    }
    field_8009A640 = field_802C0CE8;
    func_8003E2B4();
    func_8000B830();
}

void func_8000BF78(void)
{
    int temp_v0;

    temp_v0 = player_floor_test();
    if ((temp_v0 == 0x4000) && ((func_8002E538(g_current_controller->actor, 0x50) & 0xFFFF) == 0x8000) && (func_80052810(g_current_controller, 0x104, 0) == temp_v0)) {
        field_802C194C = g_player_controller;
        func_8005AA28();
    }
    func_8000B830();
}

void func_8000C354(void)
{
    int value1;
    int value2;
    int temp_v1;

    func_80034C8C(g_current_controller->actor, &value1, &value2);
    if (func_80031DDC(g_current_controller) == 0x4000) {
        temp_v1 = value1;
        value1 = value2;
        value2 = temp_v1;
    }
    if ((value1 >= 0x141) && (value2 >= 0x227)) {
        func_80041ABC();
    }
    func_8000B830();
}
