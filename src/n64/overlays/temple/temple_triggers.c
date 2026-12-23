/* Temple: trigger watchers. */
#include "actors.h"
#include "scene_trigger.h"

extern int temple_player_overlaps_trigger(int);
extern Actor *temple_create_exit_actor(void);
extern void transition_to_mapped_stage(void);
extern void texture_release(int id);
extern void palette_release(short id);
extern void palette_free(short id);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern byte field_801AE581;
extern byte field_801AE589;
extern int temple_player_overlaps_trigger_13(void);
extern void temple_run_trigger_13_action(void);
extern Trigger *scene_trigger;
extern int actor_bottom_fixed(Actor *a);

void temple_wait_for_trigger_13_action(void) {
    u16 action;
    field_801AE589 = 0;
    field_801AE581 = 0;
    for (;;) {
        if (player_actor->x > 0x4DF97) {
            action = g_player_controller->action;
            if ((action != 0x308) & (action != 0x30A)) {
                if (action != 0x200 && action != 0x201)
                    goto wait;
            }
            if ((int)player_actor->velocity_x > 0 && temple_player_overlaps_trigger_13())
                break;
        }
    wait:
        controller_wait(1);
    }
    player_actor->acceleration_y = 0;
    actor_clear_motion(player_actor);
    g_player_controller->saved_entry = temple_run_trigger_13_action;
    install_action(g_player_controller, temple_run_trigger_13_action);
    controller_exit_current();
}

/* Fixed-index variant of the bottom-offset test at Temple 802EF5E4. */
int temple_player_overlaps_trigger_13(void)
{
    int result = 0;
    if (scene_trigger[13].active
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 <= scene_trigger[13].y
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 >= scene_trigger[13].y - scene_trigger[13].height
        && (player_actor->x >> 8) >= scene_trigger[13].x - (scene_trigger[13].width >> 1))
        result = (player_actor->x >> 8) <= scene_trigger[13].x + (scene_trigger[13].width >> 1);
    return result;
}

int temple_player_overlaps_trigger(int id)
{
    int result = 0;
    if (scene_trigger[id].active
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 <= scene_trigger[id].y
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 >= scene_trigger[id].y - scene_trigger[id].height
        && (player_actor->x >> 8) >= scene_trigger[id].x - (scene_trigger[id].width >> 1))
        result = (player_actor->x >> 8) <= scene_trigger[id].x + (scene_trigger[id].width >> 1);
    return result;
}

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
