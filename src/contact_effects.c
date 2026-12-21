#include "action_calls.h"
#include "target_access.h"

extern void effect_create_actor(int, byte *, int, int, int, int);
extern int func_80015FD8(int);
/* The caller supplies the actor. The stock routine ignores a0. */
extern int call_8002B690_actor(Actor *);
extern void func_800541D4(void), func_800579D4(void);
extern signed char func_80065200(int);
extern byte *pickup_resources;
extern void player_set_horizontal_velocity(byte *, u32);
extern void reaction_preamble(int, int, int, int);

#define CURRENT g_current_controller

static inline void create_contact_effect(Actor *source)
{
    /* A zero actor requests a new group. */
    CURRENT->actor = 0;
    gameplay_sfx_wrapper(0x145, 0, func_80065200(source->x));
    effect_create_actor(3, pickup_resources + 0x42D0,
        (u32)source->x + ((source->render & 0x10) ? -0x1E00 : 0x1E00),
        CURRENT->args[7] - 0xA800, 0, 0);
}

/* No caller established. Both sites attempt the two velocity stores
 * even if the constructor left the actor slot empty. Restore the live
 * source before continuing. See docs/omega13-contact-effects.md. */
void reaction_emit_contact_effects(void)
{
    Actor *source = CURRENT->actor;
    u16 step = 0;
    short repeat;
    int result;
    byte *stream;

    if (!CURRENT->field654)
        func_800328FC(source);
    reaction_preamble(2, 0, 0, 0);
    func_800579D4();
    if (call_8002B690_actor(CURRENT->actor) == 0x8000) {
        create_contact_effect(source);
        TARGET_AT(u32, CURRENT->actor, 0x14) = func_80015FD8(0x12000);
        TARGET_AT(u32, CURRENT->actor, 0x18) = -0x22000;
        CURRENT->actor = source;
        CURRENT->args[4] = 0;
        actor_run_airborne_motion(CURRENT->actor, 0x10333, -0x5A3D7, 0x7851, 5, 30);
        func_800541D4();
    } else {
        if ((int)CURRENT->args[6] > 0) {
            source->render |= 0x10;
            player_set_horizontal_velocity((byte *)source, 0xF4CC);
        } else {
            source->render &= ~0x10;
            player_set_horizontal_velocity((byte *)source, -0xF4CC);
        }
        /* The alternating emission phase spans both stream selections.
         * A terminating result takes precedence over the wait flag. */
        for (repeat = 0; repeat < 2; repeat++) {
            animation_select_stream(0, 0x20);
            while (((result = animation_advance((byte *)source)) & 3) != 2) {
                if ((result & 0xC000) == 0x4000)
                    controller_wait(4);
                stream = CURRENT->stream;
                if (!(step++ & 1)) {
                    create_contact_effect(source);
                    TARGET_AT(u32, CURRENT->actor, 0x14) = func_80015FD8(0x12000);
                    TARGET_AT(u32, CURRENT->actor, 0x18) = -0x32000;
                    CURRENT->actor = source;
                }
                CURRENT->stream = stream;
            }
        }
    }
    func_800328FC(source);
}
