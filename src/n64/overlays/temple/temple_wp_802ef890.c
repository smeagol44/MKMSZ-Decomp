#include "actors.h"
extern int temple_player_overlaps_trigger(int);
extern Actor *temple_create_exit_actor(void);
extern void transition_to_mapped_stage(void);
extern void texture_release(int id);
extern void palette_release(short id);
extern void palette_free(short id);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);

void temple_watch_exit_triggers(void)
{
    Actor *a;

    for (;;) {
        while (!temple_player_overlaps_trigger(6))
            controller_wait(0x3C);
        a = temple_create_exit_actor();
        while ((!temple_player_overlaps_trigger(1) || g_player_controller->action != 0x308) && temple_player_overlaps_trigger(6))
            controller_wait(2);
        if (temple_player_overlaps_trigger(6))
            break;
        if (a != 0) {
            actor_list_remove(a, &active_actors);
            texture_release((short) a->texture_copy);
            /* Direct free precedes the cache decrement even if shared. */
            palette_free(a->palette + 0x80);
            palette_release(a->palette + 0x80);
        }
    }
    controller_wait(10);
    g_current_controller->arg0 = 0;
    controller_clone_alloc(0x15, transition_to_mapped_stage);
    controller_exit_current();
}
