#include "action_calls.h"
#include "bridge_floor.h"
#include "event_region.h"
#include "stage_sound.h"

extern Trigger *scene_trigger;
extern short field_802F221C;
extern signed char sfx_pan_at_world_x(int);

#define X (player_actor->x >> 8)
#define Y (player_actor->y >> 8)
#define ON_FLOOR (Y == PLATFORM.y && X >= PLATFORM.x + PLATFORM.left && X <= PLATFORM.x + PLATFORM.right)
#define RANGE (regions[559].x - X)

/* The two legs use different camera offsets. Keep testing the updated
 * height and the current actor position after each sound update. */
#define MOVE(offset) { \
    for (i = 0; i < 192; ++i) { \
        EventRegion *regions = scene_objects; \
        int d = RANGE; \
        if (d < 0) d = X - regions[559].x; \
        d >>= 2; \
        if (d > 127) d = 127; \
        d = 127 - d; \
        sound.trigger.level = d; \
        sound.trigger.pan = sfx_pan_at_world_x(regions[559].x); \
        wess_queue_tag_update(0x13, &sound); \
        scene_objects[724].y += step; \
        scene_objects[559].y += step; \
        PLATFORM.y += step; \
        if (ON_FLOOR) { \
            trigger_window.max_y = ((u32)PLATFORM.y << 8) - (offset); \
            trigger_window.min_y = ((u32)PLATFORM.y << 8) - (offset); \
        } \
        PLATFORM.step = step; \
        PLATFORM.flags |= 0x77; \
        controller_wait(2); \
    } \
}

void bridge_run_lift_cycle(void)
{
    StageSound sound;
    int i, step = -4;

    field_802F221C = 0;
    for (;;) {
        if (!field_802F221C) {
            controller_wait(8);
            continue;
        }
        if (!ON_FLOOR) {
            controller_wait(2);
            continue;
        }
        controller_wait(12);
        sfx_play_tagged(0x225, 0x13, 0, &sound.trigger);
        MOVE(0x20000);
        controller_wait(240);
        step = -step;
        MOVE(0x14000);
        step = -step;
        field_802F221C = 0;
        PLATFORM.step = 0;
        scene_trigger[23].active = 1;
        sfx_stop_descriptor(0x225);
    }
}
