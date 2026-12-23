#include "action_calls.h"
#include "scene_trigger.h"
#include "target_access.h"

/* wind_sources.c acquires the palette, clears the sixteen busy words and
 * lists up to four nearby triggers. Only this process uses all three. */
extern int field_802F6878[4], field_802F69C4, field_802F69E0[16];
extern Trigger *scene_trigger;
extern byte *player_package;
extern short field_802F6636;
extern int texture_acquire(short, short);
extern void texture_release(int);
extern int random_uniform(int), random_spread(int);
extern void actor_run_timed_motion(Actor *, int, int, int, u16, int);
extern void debris_tick_airborne(void);

#define SELF g_current_controller
#define OWNED TARGET_RECORD(Actor, owner->actor)
#define SOURCE scene_trigger[field_802F6878[source]]

/* The launcher leaves the busy-word index in +6E0 and the list index in
 * args[6]. The selector then replaces +6E0 with the new actor. */
void wind_launch_source_debris(void)
{
    int slot = (int)SELF->actor;
    int source = SELF->args[6];
    int texture, offset;
    u32 *selector;
    Controller *owner;

    texture = texture_acquire(32, 32);
    if (texture < 0)
        controller_exit_current();
    random_uniform(5);
    offset = field_802F6636 * 4 + 0xF88;
    selector = (u32 *)(player_package + offset);
    actor_from_selector(selector, 0, player_package, 1);
    owner = SELF;
    OWNED->texture_copy = texture;
    OWNED->x = SOURCE.x << 8;
    OWNED->y = SOURCE.y << 8;
    OWNED->z = SOURCE.z << 8;
    owner->floor_y = (SOURCE.y + 500) << 8;
    OWNED->render = 0x40;
    OWNED->flags = 2;
    OWNED->body_height = 108;
    OWNED->palette = field_802F69C4 - 128;
    selector = (u32 *)*selector;
    owner->stream = player_package + (u32)selector;
    actor_list_insert(owner->actor, &active_actors);
    animation_advance((byte *)SELF->actor);
    SELF->args[4] = (u32)debris_tick_airborne;
    actor_run_timed_motion(SELF->actor, random_spread(0x18000), 0xFFF20000, 0x8000, 2, -1);
    field_802F69E0[slot] = 0;
    actor_list_remove(SELF->actor, &active_actors);
    texture_release(texture);
    controller_exit_current();
}
