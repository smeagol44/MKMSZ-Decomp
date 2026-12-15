/* Task 8B W3: hand reconstructions in global code 0x80040000-0x8004FFFF.
 * Names are analysis labels; field views come from actors.h. */
#include "action_calls.h"
extern void func_8002B874(void);
extern void func_80047160(u16, int, int, int, int, int *, int);
extern void func_80064D08(int, int, int, signed char);
extern void texture_release(int);
extern int func_80035088(Actor *, int);
extern int func_8004CF3C(Actor *, int);
extern u16 field_802ECD88;

#define TICK(test)                                                          \
    if (!(tick & 7))                                                        \
        func_80064D08(0x182, 3, 0, func_80064FA4());                        \
    if (hit == 0x4000)                                                      \
        hit = func_8004CF3C(g_current_controller->actor, test) & 0xFFFF;    \
    if (hit == 0x8000) {                                                    \
        if (field_802ECD88 == 1)                                            \
            goto bounce;                                                    \
        goto fall;                                                          \
    }

/* Observed: spawns an effect actor (func_80047160, texture slot returned via
 * pointer), then runs five timed movement phases (7, 20, 20, 20 frames, then
 * until func_80035088(actor, 0xA0) is non-zero) mirrored by args[1] == 0x10.
 * Every 8th frame plays cue 0x182; func_8004CF3C is polled until it reports
 * something other than 0x4000, and 0x8000 ends the flight: field_802ECD88 == 1
 * gives a 40-frame bounce, otherwise cue 0x185 and a 40-frame fall.  The 0x8000
 * test sits in every loop (GCC cross-jumps them; the constant 1 is reloaded per
 * loop in the ROM). */
void func_80041E54(void)
{
    int texture;
    int i, tick, hit, dx, dphase;

    func_80047160(g_current_controller->actor->field78, 1, 0x46, 0x1E, 0x1E, &texture, 0x33EDC);
    func_8002B874();
    tick = 0;
    hit = 0x4000;
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x5C00;
        dx = 0x7000;
        g_current_controller->actor->field14 = -0xA0000;
    } else {
        g_current_controller->actor->x += 0x5C00;
        dx = -0x7000;
        g_current_controller->actor->field14 = 0xA0000;
    }
    func_8002FE54(1, 1);
    i = 0;
    do {
        tick++;
        TICK(0x11);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->field14 += dx;
        controller_wait(1);
    } while (i < 7);
    dphase = 0x2000;
    i = 0;
    g_current_controller->actor->phase = -0x30000;
    do {
        tick++;
        TICK(0x11);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->field14 += dx;
        g_current_controller->actor->phase += dphase;
        controller_wait(1);
    } while (i < 0x14);
    if (g_current_controller->args[1] == 0x10) {
        dx = -0x4000;
        g_current_controller->actor->field14 = 0xA0000;
    } else {
        dx = 0x4000;
        g_current_controller->actor->field14 = -0xA0000;
    }
    dphase = -0x4000;
    i = 0;
    g_current_controller->actor->phase = 0x40000;
    do {
        tick++;
        TICK(0x12);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->field14 += dx;
        g_current_controller->actor->phase += dphase;
        controller_wait(1);
    } while (i < 0x14);
    dphase = 0x2000;
    i = 0;
    g_current_controller->actor->phase = -0x30000;
    do {
        tick++;
        TICK(0x12);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->field14 += dx;
        g_current_controller->actor->phase += dphase;
        controller_wait(1);
    } while (i < 0x14);
    if (g_current_controller->args[1] == 0x10) {
        dx = 0x4000;
        g_current_controller->actor->field14 = -0xA0000;
    } else {
        dx = -0x4000;
        g_current_controller->actor->field14 = 0xA0000;
    }
    g_current_controller->actor->phase = 0x48000;
    dphase = -0x4000;
    i = 0;
    do {
        tick++;
        TICK(0x11);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->field14 += dx;
        g_current_controller->actor->phase += dphase;
        controller_wait(1);
    } while (i < 0x14);
    dx = -dx;
    do {
        tick++;
        TICK(0x11);
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->field14 += dx;
        controller_wait(1);
    } while (!func_80035088(g_current_controller->actor, 0xA0));
    goto done;
bounce:
    func_8002FE54(1, 1);
    g_current_controller->actor->field14 = (int)g_current_controller->actor->field14 >> 2;
    g_current_controller->actor->field14 = -g_current_controller->actor->field14;
    i = 0;
    g_current_controller->actor->phase = -0x40000;
    do {
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->phase += 0xA000;
        controller_wait(1);
    } while (i < 0x28);
    goto done;
fall:
    i = 0;
    func_80064D08(0x185, 3, 0, func_80064FA4());
    do {
        i++;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
    } while (i < 0x28);
done:
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    func_80028564();
}
