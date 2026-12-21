/* Held trial. A shortened pool can leave an unguarded camera target
 * empty. See docs/campaigns/omega/11/omega11-fire.md. */
#include "action_calls.h"
#include "trigger_switch.h"
#include "stage_sound.h"

extern int field_800C2564, field_800EEC1C;
extern short field_802C1A04;
extern int fire_802F18FC, fire_802F1920, fire_802F1904;
extern StageSound fire_802F1908;
extern void func_8003A694(void), func_8003A990(void), func_8003ABF8(void);
extern void fire_hold_camera_window(void), func_80064D78(int);

typedef struct { u32 regions, floors, walls; } GeometryLists;

#define CAMERA(i, enabled, xoff, yoff, id) { \
    register short *list __asm__("$7") = (short *)targets[i]->args[2]; \
    g_current_controller->arg0 = 30; \
    g_current_controller->records = (struct Pickup *)(((u32)field_800C2568[*list].field0 << 8) - (xoff)); \
    g_current_controller->args[0] = ((u32)field_800C2568[*list].field4 << 8) - (yoff); \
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

#define START(tag) func_80064EC8(0xA7, tag, 0, &fire_802F1908.params)
#define FINISH(word) { \
    while (word) controller_wait(2); \
    func_80064D78(0xA7); \
}

void func_802EDCE0(void)
{
    Controller *targets[8], **slot;
    GeometryLists *lists, *start = (GeometryLists *)g_current_controller->arg0;
    u32 regions = start->regions;
    u32 floors = start->floors;
    u32 walls = start->walls;
    u32 extra = -3;
    int ready;

    if (regions) {
        slot = targets;
        lists = start;
        do {
            /* One cursor for all three loads in GCC 2.7. */
            __asm__("" : "=r"(lists) : "0"(lists));
            g_current_controller->args[0] = 0;
            g_current_controller->records = 0;
            g_current_controller->arg0 = 0;
            g_current_controller->args[1] = regions;
            g_current_controller->args[2] = floors;
            g_current_controller->args[3] = walls;
            g_current_controller->args[4] = extra;
            *slot++ = controller_clone_alloc(0x28, func_8003A694);
            lists++;
            regions = lists->regions;
            floors = lists->floors;
            walls = lists->walls;
        } while (regions);
    }

    if (field_800C2564) {
        fire_802F18FC = 2;
        g_current_controller->arg0 = (int)targets[0];
        g_current_controller->records = (struct Pickup *)256;
        g_current_controller->args[0] = 256;
        g_current_controller->args[1] = 12;
        g_current_controller->args[2] = (u32)&fire_802F18FC;
        controller_clone_alloc(0x29, func_8003A990);
        controller_wait(300);
        field_800EEC1C = 0;
        field_802C1A04 = 1;
        controller_wait(1500);
        controller_exit_current();
    }
    for (;;) {
        if (fire_802F18FC == 1) {
            CAMERA(0, 1, 0, 0, 0x2A);
            START(0x13);
            MOVE(0, 0, 640, 5, fire_802F18FC, 0, 0x2B, func_8003A990);
            FINISH(fire_802F18FC);
        }
        if (fire_802F1920 == 1) {
            CAMERA(1, 0, 0, 0, 0x2C);
            START(0x13);
            MOVE(1, 0, 800, 4, fire_802F1920, 0, 0x2D, func_8003A990);
            FINISH(fire_802F1920);
        }
        ready = fire_802F1904;
        if (ready == 1) {
            START(0x13);
            MOVE(1, 0, 800, 3, fire_802F1920, 0, 0x2E, func_8003A990);
            CAMERA(2, ready, 0x6000, 0xA000, 0x2F);
            START(0x14);
            MOVE(2, -400, 0, ready, fire_802F1904, ready, 0x30, func_8003ABF8);
            FINISH(fire_802F1904);
        }
        controller_wait(2);
    }
}
