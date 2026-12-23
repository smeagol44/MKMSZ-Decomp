#include "actors.h"
extern void controller_wait(int ticks);
extern byte *animation_select_stream(u16 bank, short index);
extern void fighter_place_on_floor(void);
extern int animation_advance(byte *);
extern void actor_face_opponent(Actor *actor);
extern void fighter_land_vertical_jump(void);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void action_exit(Actor *actor);
extern void fighter_get_up_stub(void);

/* Both ports compare the signed low half of incoming v1 with 160.
 * Keep the actor load before the shift into v0. */
void throw_airborne_pair_partner(void)
{
    Actor *a = g_current_controller->actor;
    register int incoming __asm__("$3");
    register int side __asm__("$2");
    __asm__("" : "=r"(incoming) : "r"(a));
    side = (short)incoming;
    *(short *)&a->x = side < 160 ? 0x106 : 0x39;
    *(short *)&a->y = 0xEF;
    animation_select_stream(0, 0x16);
    g_current_controller->stream += 4;
    animation_advance((byte *)a);
    actor_face_opponent(a);
    a->acceleration_y = 0;
    a->velocity_y = 0xFFF4B852;
    do {
        controller_wait(1);
    } while (g_current_controller->floor_y < *(short *)&a->y);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(a, 0, a->velocity_y, 0xF0A3, 0xFFF, -1);
    fighter_place_on_floor();
    g_current_controller->floor_y = *(short *)&a->y;
    g_current_controller->actor->flags &= ~0x100;
    fighter_get_up_stub();
    fighter_land_vertical_jump();
    action_exit(a);
}
