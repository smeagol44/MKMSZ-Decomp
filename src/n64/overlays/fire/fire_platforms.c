/* Three lever driven platforms. The boss arena reuses the entry with its
 * own list table and only moves the first group.
 *
 * Every camera request reads the target's floor list without a null
 * check, as the original does. With the ordinary controller pool every
 * clone succeeds. With a shortened pool the read goes to low memory.
 * See docs/campaigns/sigma/sigma3.md. */
#include "action_calls.h"
#include "target_access.h"
#include "trigger_switch.h"
#include "fire.h"

extern int fire_boss_route, field_800EEC1C;
extern short field_802C1A04;
extern void geometry_group_follow_offset(void), geometry_offset_increase_decrease(void), geometry_offset_decrease_increase(void);
extern void fire_hold_camera_window(void), sfx_stop_descriptor(int);

#define CAMERA(i, enabled, xoff, yoff, id) { \
    floors = TARGET_AT(u32, targets[i], 0x704); \
    g_current_controller->arg0 = 30; \
    g_current_controller->records = (struct Pickup *)(((u32)scene_floors[*(short *)floors].x << 8) - (xoff)); \
    g_current_controller->args[0] = ((u32)scene_floors[*(short *)floors].y << 8) - (yoff); \
    g_current_controller->args[1] = enabled; \
    controller_clone_alloc(id, fire_hold_camera_window); \
}

#define MOVE(i, lo, hi, step, word, slot, id, entry) { \
    word = 2; \
    g_current_controller->arg0 = (int)targets[i]; \
    g_current_controller->args[0] = hi; \
    g_current_controller->args[1] = step; \
    g_current_controller->records = (struct Pickup *)(lo); \
    g_current_controller->args[2] = (u32)&word; \
    g_current_controller->args[3] = slot; \
    controller_clone_alloc(id, entry); \
}

#define START(tag) sfx_play_tagged(0xA7, tag, 0, &fire_platform_sound.trigger)
#define FINISH(word) { \
    while (word) controller_wait(2); \
    sfx_stop_descriptor(0xA7); \
}

void fire_run_switch_platforms(void)
{
    Controller *targets[8], **slot;
    GeometryLists *start = (GeometryLists *)g_current_controller->arg0;
    u32 regions = start->regions;
    u32 floors = start->floors;
    u32 walls = start->walls;
    u32 extra = -3;
    int ready, n;

    if (regions) {
    slot = targets;
    n = 0;
    do {
            g_current_controller->args[0] = 0;
            g_current_controller->records = 0;
            g_current_controller->arg0 = 0;
            g_current_controller->args[1] = regions;
            g_current_controller->args[2] = floors;
            g_current_controller->args[3] = walls;
            g_current_controller->args[4] = extra;
            *slot = controller_clone_alloc(0x28, geometry_group_follow_offset);
            slot++;
            n++;
            regions = start[n].regions;
            floors = start[n].floors;
            walls = start[n].walls;
    } while (regions);
    }
    if (fire_boss_route) {
        fire_switch_request_0 = 2;
        g_current_controller->arg0 = (int)targets[0];
        g_current_controller->records = (struct Pickup *)256;
        g_current_controller->args[0] = 256;
        g_current_controller->args[1] = 12;
        g_current_controller->args[2] = (u32)&fire_switch_request_0;
        controller_clone_alloc(0x29, geometry_offset_increase_decrease);
        controller_wait(300);
        field_800EEC1C = 0;
        field_802C1A04 = 1;
        controller_wait(1500);
        controller_exit_current();
    }
    for (;;) {
        if (fire_switch_request_0 == 1) {
            CAMERA(0, 1, 0, 0, 0x2A);
            START(0x13);
            MOVE(0, 0, 640, 5, fire_switch_request_0, 0, 0x2B, geometry_offset_increase_decrease);
            FINISH(fire_switch_request_0);
        }
        if (fire_switch_request_1 == 1) {
            CAMERA(1, 0, 0, 0, 0x2C);
            START(0x13);
            MOVE(1, 0, 800, 4, fire_switch_request_1, 0, 0x2D, geometry_offset_increase_decrease);
            FINISH(fire_switch_request_1);
        }
        ready = fire_switch_request_2;
        if (ready == 1) {
            START(0x13);
            MOVE(1, 0, 800, 3, fire_switch_request_1, 0, 0x2E, geometry_offset_increase_decrease);
            CAMERA(2, ready, 0x6000, 0xA000, 0x2F);
            START(0x14);
            MOVE(2, -400, 0, ready, fire_switch_request_2, ready, 0x30, geometry_offset_decrease_increase);
            FINISH(fire_switch_request_2);
        }
        controller_wait(2);
    }
}
