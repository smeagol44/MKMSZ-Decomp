#include "actors.h"
extern void set_actor_channels(Actor *a, int value);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern int actor_outside_padded_view(Actor *a);
extern void projectile_remove_actor_and_exit(Actor *actor);
extern void strike_store_record_pointer(int);
extern int strike_test_contact_by_index(Actor *, int);
extern signed char sfx_pan_from_view(void);
extern void wess_queue_tag_update(int value, void *record);
extern byte field_802C1B88[];

int projectile_run_flight(Actor *actor, u16 arg)
{
    int n = 0x40;
    u16 r;
    g_current_controller->field680 = g_current_controller->args[4];
    strike_store_record_pointer(arg);
    do {
        controller_wait(1);
        field_802C1B88[5] = sfx_pan_from_view();
        wess_queue_tag_update(7, field_802C1B88);
        animation_rate_advance();
        if (actor_outside_padded_view(g_current_controller->actor))
            projectile_remove_actor_and_exit(actor);
        if (n-- < 0)
            projectile_remove_actor_and_exit(actor);
        if (g_current_controller->field680)
            ((Process)g_current_controller->field680)();
        strike_store_record_pointer(arg);
        r = strike_test_contact_by_index(actor, arg);
        set_actor_channels(g_current_controller->actor, n * 2);
    } while (r == 0x4000);
    return r;
}
