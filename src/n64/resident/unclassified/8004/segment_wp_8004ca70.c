#include "actors.h"
extern void controller_wait(int ticks);
extern void animation_play_phase(u16 ticks);
extern void projectile_remove_actor_and_exit(Actor *actor);
extern void animation_skip_phase(void);
extern int animation_advance(byte *);
extern int strike_test_contact_by_index(Actor *, int);
extern short field_800EEC20;
extern short D_802C19D4;
void special_ice_shower_projectile(void)
{
    Actor *a = g_current_controller->actor;
    short limit;
    animation_skip_phase();
    *(short *)&a->x = *(short *)&g_current_controller->opponent_actor->x + g_current_controller->args[7];
    animation_advance((byte *)a);
    *(short *)&a->y = D_802C19D4 - 0x196;
    controller_wait(8);
    limit = field_800EEC20 - 0xB4;
    a->velocity_y = 0xA570A;
    *(short *)&a->y += 0xF0;
    do {
        controller_wait(1);
        if ((u16)strike_test_contact_by_index(a, 0x12) == 0x8000) {
            a->velocity_y = 0x3C28F;
            animation_play_phase(3);
            projectile_remove_actor_and_exit(a);
        }
    } while (*(short *)&a->y < limit);
    a->velocity_y = 0;
    a->velocity_x = 0;
    *(short *)&a->y = limit;
    animation_play_phase(3);
    projectile_remove_actor_and_exit(a);
}
