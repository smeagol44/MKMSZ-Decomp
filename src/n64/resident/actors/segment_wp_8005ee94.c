#include "actors.h"

/* The duplicate inherits the original actor's inline bounds pointer.
 * Refresh +60..+9F including that pointer and both resource selectors. */
typedef struct { u32 words[16]; } EffectFrame;
#define EFFECT_FRAME(a) (*(EffectFrame *)((byte *)(a) + 0x60))

void effect_follow_owner(void)
{
    Controller *owner = (Controller *)g_current_controller->args[6];
    while (owner->args[3]) {
        EFFECT_FRAME(g_current_controller->actor) = EFFECT_FRAME(owner->actor);
        g_current_controller->actor->frame_pending = 0;
        controller_wait(4);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
