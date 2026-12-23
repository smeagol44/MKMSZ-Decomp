#include "action_calls.h"
#include "target_access.h"
extern void fire_god_run_fragment(void);

/* +680 is a signed direction here. Re-read the parent after each
 * allocation, then publish its actor in the delay slot of the wait. */
void fire_god_emit_fragments(void)
{
    int i;
    register Controller *child __asm__("$5");
    Controller *owner;
    for (i = 0; i < 10; i++) {
        child = controller_clone_alloc(0x15, fire_god_run_fragment);
        owner = g_current_controller;
        TARGET_AT(int, child, 0x680) = -1;
        TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = owner->actor;
        controller_wait(2);
        child = controller_clone_alloc(0x15, fire_god_run_fragment);
        owner = g_current_controller;
        TARGET_AT(int, child, 0x680) = 1;
        TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = owner->actor;
        controller_wait(2);
    }
    controller_exit_current();
}
