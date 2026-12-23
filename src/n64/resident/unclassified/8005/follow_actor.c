#include "action_calls.h"
extern int return_zero(void);
extern Actor *actor_alloc(void);
extern void actor_copy(Actor *, Actor *);

void effect_poll_stub_forever(void)
{
    /* o32 scratch at sp+0x10..+0x17. Only the first word is written. */
    int result[2];
    for (;;) {
        result[0] = return_zero();
        controller_wait(6);
    }
}

void actor_mirror_copy_process(void)
{
    u32 dx = g_current_controller->args[6];
    u32 dy = g_current_controller->args[7];
    Actor *source = g_current_controller->actor;
    Actor *copy = actor_alloc();
    if (!copy)
        controller_exit_current();
    actor_copy(copy, g_current_controller->actor);
    actor_list_insert(copy, &active_actors);

    for (;;) {
        /* Preserve the list link created at insertion. */
        __builtin_memcpy((byte *)copy + 4, (byte *)source + 4, sizeof(Actor) - 4);
        copy->x += dx;
        copy->y += dy;
        controller_wait(2);
    }
}
