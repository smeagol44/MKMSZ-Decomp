#include "input_history.h"

extern void func_80014840(int, void *);
extern void controller_exit_current(void);
extern short field_802ECE18;
extern int field_8009A9C4;
extern u32 field_8009A8EC;
extern byte field_802C1018[], field_802ECDA0[], field_801AF3B0[];
extern byte field_802C0CF8[], field_802C0C20[], field_800EEBC0[];

/* Each callback has a separate entry point. Only the first two groups
 * and part of the third explicitly call 80028564 after dispatch. */
void func_80014860(void)
{
    func_800155C0(0, field_802C1018, 0, 0);
    controller_exit_current();
}

void func_80014898(void)
{
    func_800155C0(1, field_802C1018, 0, 0);
    controller_exit_current();
}

void func_800148D0(void)
{
    func_800155C0(2, field_802C1018, 0, 0);
    controller_exit_current();
}

void func_80014908(void)
{
    func_800155C0(3, field_802C1018, 0, 0);
    controller_exit_current();
}

void func_80014940(void)
{
    func_800155C0(4, field_802C1018, 0, 0);
    controller_exit_current();
}

void func_80014978(void)
{
    func_800155C0(5, field_802C1018, 0, 0);
    controller_exit_current();
}

void func_800149B0(void)
{
    func_800155C0(0, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void func_800149E8(void)
{
    func_800155C0(1, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void func_80014A20(void)
{
    func_800155C0(2, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void func_80014A58(void)
{
    func_800155C0(3, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void func_80014A90(void)
{
    func_800155C0(4, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void func_80014AC8(void)
{
    func_800155C0(5, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void func_80014B00(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(0, field_801AF3B0);
    func_800155C0(0, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void func_80014B58(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(1, field_801AF3B0);
    func_800155C0(1, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void func_80014BB0(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(2, field_801AF3B0);
    func_800155C0(2, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void func_80014C08(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(3, field_801AF3B0);
    func_800155C0(3, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void func_80014C60(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(4, field_801AF3B0);
    func_800155C0(4, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void func_80014CB8(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(5, field_801AF3B0);
    func_800155C0(5, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void func_80014D50(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(0, field_802C0CF8);
    func_800155C0(0, field_802C0CF8, 1, 1);
    controller_exit_current();
}

void func_80014E88(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(3, field_802C0CF8);
    func_800155C0(3, field_802C0CF8, 1, 1);
    controller_exit_current();
}

void func_80015114(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(6, field_802C0C20);
    func_800155C0(6, field_802C0C20, 0, 1);
}

void func_80015164(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(9, field_802C0C20);
    func_800155C0(9, field_802C0C20, 0, 1);
}

void func_800151B4(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(7, field_802C0C20);
    func_800155C0(7, field_802C0C20, 0, 1);
}

void func_80015204(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(8, field_802C0C20);
    func_800155C0(8, field_802C0C20, 0, 1);
}

void func_80015274(void)
{
    if (--field_8009A9C4 < 0) field_8009A9C4 = 0;
    if ((u16)field_802ECE18 == 1) func_80014840(6, field_800EEBC0);
    func_800155C0(6, field_800EEBC0, 1, 1);
}

void func_800152EC(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(9, field_800EEBC0);
    func_800155C0(9, field_800EEBC0, 1, 1);
}

void func_8001533C(void)
{
    if (++field_8009A9C4 >= 10) field_8009A9C4 = 9;
    if ((u16)field_802ECE18 == 1) func_80014840(7, field_800EEBC0);
    func_800155C0(7, field_800EEBC0, 1, 1);
}

void func_800153B8(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(8, field_800EEBC0);
    func_800155C0(8, field_800EEBC0, 1, 1);
}

void func_800154B4(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(10, field_801AF3B0);
    func_800155C0(10, field_801AF3B0, 0, 1);
}

void func_80015530(void)
{
    if ((u16)field_802ECE18 == 1) func_80014840(11, field_801AF3B0);
    field_8009A8EC++;
    func_800155C0(11, field_801AF3B0, 0, 1);
}
