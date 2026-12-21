#include "action_calls.h"
extern int mirror_frame_ticks;
extern void texture_release(int);

/* The constructor replaces inherited +714 with the second actor.
 * Both actors borrow one texture. Save its ID before either free. */
void animate_mirrored_companion(void)
{
    int ticks = mirror_frame_ticks;
    Actor *mirror = (Actor *)g_current_controller->args[6];
    Bounds *bounds;
    int texture;

    if (*(u32 *)g_current_controller->stream) {
        do {
            animation_advance((byte *)g_current_controller->actor);
            /* Preserve the list link. The bounds pointer still addresses
             * the primary's local bounds after the payload copy. */
            __builtin_memcpy((byte *)mirror + 4,
                             (byte *)g_current_controller->actor + 4, sizeof(Actor) - 4);
            bounds = mirror->bounds;
            mirror->x = (u32)mirror->x + ((u32)bounds->dx << 9);
            mirror->field38 = (u32)mirror->field38 + ((u32)bounds->dx << 9);
            mirror->render |= 0x10;
            mirror->fieldFA = 0;
            controller_wait((u16)ticks);
        } while (*(u32 *)g_current_controller->stream);
    }
    texture = (short)g_current_controller->actor->texture_copy;
    actor_list_remove(g_current_controller->actor, &active_actors);
    actor_list_remove(mirror, &active_actors);
    controller_wait(2);
    texture_release(texture);
    controller_exit_current();
}
