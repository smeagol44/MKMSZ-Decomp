/* Held trial. A shortened pool can leave an unguarded camera target
 * empty. See docs/campaigns/omega/11/omega11-fire.md. */
#include "action_calls.h"
#include "target_access.h"
#include "trigger_switch.h"
#include "fire.h"

extern int field_800C2564, field_800EEC1C;
extern short field_802C1A04;
extern void func_8003A694(void), func_8003A990(void), func_8003ABF8(void);
extern void fire_hold_camera_window(void), sfx_stop_descriptor(int);

#define CAMERA(i, enabled, xoff, yoff, id) { \
    floors = TARGET_AT(u32, targets[i], 0x704); \
    g_current_controller->arg0 = 30; \
    g_current_controller->records = (struct Pickup *)(((u32)field_800C2568[*(short *)floors].x << 8) - (xoff)); \
    g_current_controller->args[0] = ((u32)field_800C2568[*(short *)floors].y << 8) - (yoff); \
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

#define START(tag) func_80064EC8(0xA7, tag, 0, &fire_platform_sound.params)
#define FINISH(word) { \
    while (word) controller_wait(2); \
    sfx_stop_descriptor(0xA7); \
}

void func_802EDCE0(void)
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
            *slot = controller_clone_alloc(0x28, func_8003A694);
            slot++;
            n++;
            regions = start[n].regions;
            floors = start[n].floors;
            walls = start[n].walls;
    } while (regions);
    }
    if (field_800C2564) {
        fire_switch_request_0 = 2;
        g_current_controller->arg0 = (int)targets[0];
        g_current_controller->records = (struct Pickup *)256;
        g_current_controller->args[0] = 256;
        g_current_controller->args[1] = 12;
        g_current_controller->args[2] = (u32)&fire_switch_request_0;
        controller_clone_alloc(0x29, func_8003A990);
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
            MOVE(0, 0, 640, 5, fire_switch_request_0, 0, 0x2B, func_8003A990);
            FINISH(fire_switch_request_0);
        }
        if (fire_switch_request_1 == 1) {
            CAMERA(1, 0, 0, 0, 0x2C);
            START(0x13);
            MOVE(1, 0, 800, 4, fire_switch_request_1, 0, 0x2D, func_8003A990);
            FINISH(fire_switch_request_1);
        }
        ready = fire_switch_request_2;
        if (ready == 1) {
            START(0x13);
            MOVE(1, 0, 800, 3, fire_switch_request_1, 0, 0x2E, func_8003A990);
            CAMERA(2, ready, 0x6000, 0xA000, 0x2F);
            START(0x14);
            MOVE(2, -400, 0, ready, fire_switch_request_2, ready, 0x30, func_8003ABF8);
            FINISH(fire_switch_request_2);
        }
        controller_wait(2);
    }
}
