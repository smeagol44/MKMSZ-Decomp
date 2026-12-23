#include "action_calls.h"
#include "restart.h"
extern Controller *field_800C11CC;
extern short field_802C184C;
extern int field_802E829C;
extern Actor *field_802C1900;
extern u16 field_800A5F54[];
extern int func_800343E8(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void func_80067CD0(int, int), func_80067C34(void), earth_boss_apply_damage(int), earth_boss_mirror(void);
extern void earth_boss_guard_above(void);
typedef struct {
    byte pad[0x44];
    int frame_index;
} Record44;
extern Record44 *field_8010BCA0;
extern void func_8006A594(void);
void earth_boss_heavy_hit_still(void)
{
    short n = field_802C184C;
    int sfx;
    if (n) {
        if (random_permille(500) == 0x8000) sfx = 3; else sfx = 4;
        gameplay_sfx_wrapper(sfx, 0, sfx_pan_at_fixed_x(field_802C1900->x));
        earth_boss_guard_above();
    } else {
        field_802C184C = n + 1;
        if ((u16)func_800343E8() == 0x4000) earth_boss_mirror();
        earth_boss_apply_damage(5);
        field_800C11CC->action = 0x503;
        gameplay_sfx_wrapper(0x14, 0, sfx_pan_at_fixed_x(field_802C1900->x));
        gameplay_sfx_wrapper(0xAE, 6, sfx_pan_at_fixed_x(field_802C1900->x));
        func_80067CD0(field_802E829C, 0x10);
        field_8010BCA0->frame_index = 0;
        func_80067C34();
    }
    RESUME_WITH_TARGET(func_8006A594);
}
