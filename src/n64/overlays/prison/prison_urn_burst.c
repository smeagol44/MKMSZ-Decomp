#include "action_calls.h"
#include "target_access.h"
extern int random_uniform(unsigned int);
extern byte field_800B12DC[];
extern int field_802F2718;
extern void effect_create_actor(int, byte *, int, int, int, int);

static __inline__ void spawn_urn_effect(int height, int origin_x, int origin_y)
{
    Actor *actor;
    int x, y;
    register int scale __asm__("$2");
    g_current_controller->actor = 0;
    x = origin_x - ((u32)random_uniform(field_802F2718) << 8);
    y = ((u32)random_uniform(height) << 8) + origin_y;
    effect_create_actor(3, field_800B12DC, x, y, 0, 0);
    scale = random_uniform(0x180) + 0x100;
    actor = g_current_controller->actor;
    TARGET_AT(u16, actor, 0x8A) = scale;
    TARGET_DELAY_SLOT_AT(u16, actor, 0x88) = scale;
}

void prison_urn_burst(void)
{
    short i;
    field_802F2718 = 100;
    for (i = 0; i < 10; ++i)
        spawn_urn_effect(0x1D5, 0xA43300, -0x3AA00);
    controller_wait(4);
    for (i = 0; i < 5; ++i)
        spawn_urn_effect(0x1D5, 0xA43300, -0x3AA00);
    controller_wait(4);
    for (i = 0; i < 5; ++i)
        spawn_urn_effect(0xDD, 0xA43300, -0x1D500);
    for (i = 0; i < 5; ++i) {
        spawn_urn_effect(0x1D5, 0xA43300, -0x3AA00);
        controller_wait((u16)((u32)random_uniform(4) << 1));
    }
    controller_exit_current();
}
