#include "action_calls.h"
#include "fire.h"

extern void func_8003A694(void), func_8003ABF8(void);

void fire_launch_award_motion(void)
{
    /* Only slot zero is populated by 802F1768. Preserve the eight words
     * between the outgoing argument area and saved s0. */
    Controller *targets[8], **slot;
    GeometryLists *start = (GeometryLists *)g_current_controller->arg0;
    u32 regions = start->regions;
    u32 floors = start->floors;
    u32 walls = start->walls;
    u32 extra = -3;
    int n;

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
            *slot = controller_clone_alloc(0x32, func_8003A694);
            slot++;
            n++;
            regions = start[n].regions;
            floors = start[n].floors;
            walls = start[n].walls;
        } while (regions);
    }

    /* Stock startup frees the loader before this geometry request.
     * The later motion request may fail, leaving the word busy. */
    for (;;) {
        if (fire_gate_request == 1) {
            gameplay_sfx_wrapper(0x3C, 0, 64);
            fire_gate_request = 2;
            g_current_controller->arg0 = (int)targets[0];
            g_current_controller->records = (struct Pickup *)-640;
            g_current_controller->args[0] = -640;
            g_current_controller->args[1] = 6;
            g_current_controller->args[2] = (u32)&fire_gate_request;
            controller_clone_alloc(0x34, func_8003ABF8);
            controller_exit_current();
        }
        controller_wait(2);
    }
}
