#include "action_calls.h"
#include "restart.h"
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int func_800343E8(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void func_8006C27C(int);
extern void func_8006F528(void), func_8006F588(void), func_8006E2E0(void), func_8006E42C(void);

void func_8006CA38(void)
{
    field_800C11DC->action = 0x701;
    if ((u16)func_800343E8() == 0x4000) func_8006F528();
    func_8006C27C(1);
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 3 : 4, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 0x20D : 0x20E, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    if (random_permille(500) == 0x8000)
        func_8006E2E0();
    else
        func_8006E42C();
    RESUME(func_8006F588);
}
