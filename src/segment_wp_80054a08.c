#include "actors.h"
extern void controller_wait(int ticks);
extern byte *animation_select_stream(u16 bank, short index);
extern void func_8002FF18(void);
extern int animation_advance(byte *);
extern void func_80031EF0(Actor *actor);
extern void func_800320A4(void);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void func_800328FC(Actor *actor);
extern void func_80054994(void);

/* Both ports compare the signed low half of incoming v1 with 160.
 * Keep the actor load before the shift into v0. */
void func_80054A08(void)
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
    func_80031EF0(a);
    a->step = 0;
    a->phase = 0xFFF4B852;
    do {
        controller_wait(1);
    } while (g_current_controller->floor_y < *(short *)&a->y);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(a, 0, a->phase, 0xF0A3, 0xFFF, -1);
    func_8002FF18();
    g_current_controller->floor_y = *(short *)&a->y;
    g_current_controller->actor->flags &= ~0x100;
    func_80054994();
    func_800320A4();
    func_800328FC(a);
}
