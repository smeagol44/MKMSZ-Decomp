#include "action_calls.h"
#include "restart.h"
#include "encounter_pose.h"
extern Controller *field_800C11CC;
extern short field_802C184C;
extern int field_802E829C;
extern Actor *field_802C1900;
extern u16 field_800A5F54[];
extern int func_800343E8(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void func_80067CD0(int, int), func_80067C34(void), earth_boss_apply_damage(int), earth_boss_mirror(void);
extern EncounterPose *field_8010BCA0;
extern void func_8006A594(void);
/* A lethal transfer can leave before the 0x503 state is installed. */
void earth_boss_lift_reaction(void)
{
    if ((short)field_800A5F54[field_802C1900->field78] >> 2 < (short)field_800C11CC->field654)
        field_802C184C = 0;
    if ((u16)func_800343E8() == 0x4000) earth_boss_mirror();
    earth_boss_apply_damage(20);
    field_800C11CC->action = 0x503;
    gameplay_sfx_wrapper(0x14, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    gameplay_sfx_wrapper(0xAE, 6, sfx_pan_at_fixed_x(field_802C1900->x));
    func_80067CD0(field_802E829C, 0x12);
    field_8010BCA0->frame = 0;
    func_80067C34();
    RESUME_WITH_TARGET(func_8006A594);
}
