#include "actors.h"
/* Each entry has its own frame, saved return and complete epilogue.
 * Identical call sequences still occupy separate addresses. */
extern byte *func_8002FE54(u16, short);
extern void controller_remove_masked(u16 type, u16 mask);
extern void controller_wait(int ticks);
extern void func_80028564(void);
extern void func_80031070(u16);
extern void func_8003C9F8(void);
extern void func_8003CAF4(void);
extern void func_8004AA4C(int);
extern void func_8004E904(void);
extern void func_80052700(int threshold);
extern void func_80052D78(int first, int second);
extern void func_80053028(int, int, int, int);
extern void func_80053880(void);
extern void func_80053A4C(int, int);
extern void func_80054218(int);
extern void func_800546E8(void);
extern void func_8005480C(u16, u16);
extern void func_80055800(void);
extern void func_80055E54(int threshold);
extern void func_80057AD0(void);
extern void func_80059690(int);
extern void func_800802A4(int);
extern void func_800804F4(int, int);
extern void func_800807D4(int);

void func_8001481C(void) { controller_remove_masked(0, 0x8000); }
void func_80014D10(void) { func_80028564(); }
void func_80014D30(void) { func_80028564(); }
void func_80015254(void) { func_80028564(); }
void func_80015408(void) { func_80028564(); }
void func_8003CF8C(void) { func_80059690(4); }
void func_8003D350(void) { func_80054218(0x21); }
void func_8003D814(void)
{
    func_8002FE54(1, 1);
    func_80031070(2);
}

void func_8003D840(void)
{
    func_8002FE54(1, 2);
    func_80031070(2);
}

void func_8003D8DC(void)
{
    func_8002FE54(1, 5);
    func_80031070(2);
}

void func_80049CDC(void) { func_8004AA4C(1); }
void func_8004E8E4(void) { func_8004E904(); }
void func_80052D30(void) { func_80052D78(6, 4); }
void func_80052D54(void) { func_80052D78(5, 3); }
void func_80052E68(void) { func_80055E54(1); }
void func_80052E88(void) { func_80052700(1); }
void func_80053858(void)
{
    func_80057AD0();
    func_80053880();
}

void func_80053948(void)
{
    func_80057AD0();
    func_80053028(1, 0, 0, 0);
    func_80053A4C(3, 2);
}

void func_800557E0(void) { func_80055800(); }
void func_80055E34(void) { func_80055E54(3); }
void func_80055FE0(void)
{
    func_800546E8();
    func_8005480C(3, 1);
    controller_wait(0x384);
    func_80054218(0x21);
}

void func_80059670(void) { func_80028564(); }
void func_80064A38(int id) { func_800802A4(id); }
void func_80064A58(void) { func_800804F4(1, 3); }
void func_80064A7C(void) { func_800807D4(1); }
void func_80069408(void)
{
    func_8002FE54(1, 8);
    func_80031070(2);
}

extern void func_8004A0E0(void *);
extern byte field_800B0FC8[], field_800B0FF8[], field_800B0F98[];
extern byte field_800B1028[], field_800B0F68[], field_800B0F0C[];
extern short field_800BF308;

void func_8003C7F8(void) { func_8004A0E0(field_800B0FC8); }
void func_8003C820(void) { func_8004A0E0(field_800B0FF8); }
void func_8003C848(void) { func_8004A0E0(field_800B0F98); }

void func_8003C870(void)
{
    if (!field_800BF308) {
        func_8003CAF4();
        func_8004A0E0(field_800B1028);
    }
}

void func_8003C94C(void)
{
    func_8003C9F8();
    func_8004A0E0(field_800B0F68);
    func_80028564();
}

void func_8003C984(void)
{
    func_8003C9F8();
    func_8003CAF4();
    func_80028564();
}

void func_8003C9B4(void)
{
    if (!field_800BF308) {
        func_8003C9F8();
        func_8003CAF4();
        func_8004A0E0(field_800B0F0C);
    }
}
