#include "action_calls.h"
extern void run_scattered_particle(void);

/* Unlike emit_particles_at_owner, the emitter captures the starting
 * position once. Each particle still inherits +6E0 and reads the old
 * actor slot's render bit before allocating its own actor. */
void emit_particles_at_snapshot(void)
{
    Actor *a = g_current_controller->field684->actor;
    int x = a->x;
    int y = a->y + g_current_controller->field688;
    int z = a->z;
    u32 i;
    for (i = 0; i < g_current_controller->field680; i++) {
        Controller *child = controller_clone_alloc(0x28, run_scattered_particle);
        if (child) {
            child->arg0 = x;
            child->records = (struct Pickup *)y;
            child->args[0] = z;
        }
        controller_wait(9);
    }
    controller_exit_current();
}
