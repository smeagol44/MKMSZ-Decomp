#include "action_calls.h"
#include "restart.h"
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void prison_bridge_boss_apply_damage(int);
extern void prison_bridge_boss_mirror(void), earth_boss_turn(void), prison_bridge_boss_low_strike(void), prison_bridge_boss_quick_strike(void);

void prison_bridge_boss_light_hit(void)
{
    field_800C11DC->action = 0x701;
    if ((u16)actor_faces_player() == 0x4000) prison_bridge_boss_mirror();
    prison_bridge_boss_apply_damage(1);
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 3 : 4, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 0x20D : 0x20E, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    if (random_permille(500) == 0x8000)
        prison_bridge_boss_low_strike();
    else
        prison_bridge_boss_quick_strike();
    RESUME(earth_boss_turn);
}
