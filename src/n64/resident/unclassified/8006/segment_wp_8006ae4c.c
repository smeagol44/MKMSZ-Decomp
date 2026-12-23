#include "action_calls.h"
#include "restart.h"
extern Controller *field_800C11CC;
extern short field_802C184C;
extern int field_802E829C;
extern Actor *field_802C1900;
extern signed char sfx_pan_at_fixed_x(int);
extern void func_80067CD0(int, int), func_80067C34(void), earth_boss_apply_damage(int);
typedef struct {
    byte pad[0x44];
    int frame_index;
} Record44;
extern Record44 *field_8010BCA0;
extern void func_8006A594(void);

void earth_boss_light_hit(void)
{
    int sfx, sfx2;
    field_802C184C = 0;
    earth_boss_apply_damage(2);
    field_800C11CC->action = 0x503;
    if (random_permille(500) == 0x8000) sfx = 3; else sfx = 4;
    sfx2 = 0xB0;
    gameplay_sfx_wrapper(sfx, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    if (random_permille(500) == 0x8000) sfx2 = 0xAF;
    gameplay_sfx_wrapper(sfx2, 6, sfx_pan_at_fixed_x(field_802C1900->x));
    func_80067CD0(field_802E829C, 15);
    field_8010BCA0->frame_index = 0;
    func_80067C34();
    RESUME_WITH_TARGET(func_8006A594);
}
