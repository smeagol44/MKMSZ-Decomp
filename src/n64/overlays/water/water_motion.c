#include "action_calls.h"
#include "trigger_switch.h"

extern short view_limits_locked, field_800BF286, stage_reload_pending, field_801114EC;
extern int gameplay_hold, view_position[3];
extern short saved_player_health, g_stage_selector;
extern int field_802F2E60, field_802F2E68, field_802F2E7C, field_802F2E80;
extern int field_802F2E88, field_802F2E98, field_802F2E9C, field_802F2EAC;
extern void stage_reload_with_fade(void), geometry_offset_decrease_increase(void), geometry_group_follow_offset(void);
extern void geometry_offset_increase_decrease(void), pickup_action(void);
extern void sfx_play_panned(int, int, int);
extern Trigger *scene_trigger;
extern signed char water_802F2980;

#define MOVE(slot, y, speed, flag, type, proc) { \
    g_current_controller->arg0 = (int)children[slot]; \
    g_current_controller->arg1 = (struct Pickup *)(y); \
    g_current_controller->args[0] = (y); \
    g_current_controller->args[1] = (speed); \
    g_current_controller->args[2] = (u32)&(flag); \
    controller_clone_alloc(type, proc); \
}
#define ADD_Y(slot, dy) \
    children[slot]->arg1 = (struct Pickup *)((u32)children[slot]->arg1 + (dy))
#define AT(base, off) (*(int *)((u32)(base) + (off)))

void water_run_door_groups(void)
{
    /* Six occupied slots from the sentinel-terminated 802F2C10 table.
     * The final two words preserve the gap before saved s0. */
    Controller *children[8];
    Controller **next;
    u32 *lists;
    u32 *start = (u32 *)g_current_controller->arg0;
    u32 regions, floors, walls;
    register int ready __asm__("$18");
    register int busy __asm__("$21");
    register int distance __asm__("$22");
    register int speed __asm__("$23");
    int *view, *origin;
    int x, y;
    int state;
    Trigger *triggers;
    register int target __asm__("$3");
    register int step __asm__("$18");

    regions = start[0];
    floors = start[1];
    walls = start[2];
    step = -3;
    if (regions) {
        next = children;
        lists = start;
        do {
            __asm__("" : "=r"(lists) : "0"(lists) : "$21","$22","$23");
            g_current_controller->args[0] = 0;
            g_current_controller->arg1 = 0;
            g_current_controller->arg0 = 0;
            g_current_controller->args[1] = regions;
            g_current_controller->args[2] = floors;
            g_current_controller->args[3] = walls;
            g_current_controller->args[4] = step;
            *next++ = controller_clone_alloc(0x15, geometry_group_follow_offset);
            lists += 3;
            regions = lists[0];
            floors = lists[1];
            walls = lists[2];
        } while (regions);
    }

    /* Failed geometry allocations also prevent the first motion clone.
     * Its completion wait then blocks the accesses below. */
    if (g_stage_selector < 4) {
        field_802F2E7C = 2;
        MOVE(0, -0x100, 6, field_802F2E7C, 0x15, geometry_offset_decrease_increase);
    }
    while (field_802F2E7C)
        controller_wait(2);
    field_802F2E7C = 2;
    MOVE(2, -0x100, 6, field_802F2E7C, 0x15, geometry_offset_decrease_increase);
    while (field_802F2E7C)
        controller_wait(2);
    if (g_stage_selector < 4)
        ADD_Y(0, -300);

    ready = 1;
    busy = 2;
    distance = -256;
    speed = 4;
    /* Keep the two o32 bases into the same group of view words. */
    origin = view_position;
    view = (int *)((u32)origin - 0x2C);
    for (;;) {
        if (field_802F2E7C == ready && g_stage_selector < 4) {
            ADD_Y(0, 300);
            controller_wait(45);
            field_802F2E7C = busy;
            MOVE(0, 0, 3, field_802F2E7C, 0x4A, geometry_offset_increase_decrease);
            sfx_play_panned(0xE8, 0, 0x3F);
        }
        if (field_802F2E98 == ready) {
            field_802F2E98 = busy;
            MOVE(1, distance, speed, field_802F2E98, 0x15, geometry_offset_decrease_increase);
            sfx_play_panned(0xE8, 0, 0x3F);
        }
        if (field_802F2E88 == ready) {
            field_802F2E9C = ready;
            field_802F2E88 = busy;
            MOVE(3, distance, speed, field_802F2E88, 0x15, geometry_offset_decrease_increase);
            sfx_play_panned(0xE8, 0, 0x3F);
            while (field_802F2E88)
                controller_wait(2);
            ADD_Y(3, -3000);
            controller_wait(240);
            if (!water_802F2980) {
                ADD_Y(3, 3000);
                controller_wait(2);
                field_802F2E88 = busy;
                MOVE(3, 0, speed, field_802F2E88, 0x15, geometry_offset_increase_decrease);
                sfx_play_panned(0xE8, 0, 0x3F);
                while (field_802F2E88)
                    controller_wait(2);
                field_802F2E9C = 0;
            }
        }
        if (field_802F2E80 == ready) {
            field_802F2E80 = busy;
            field_802F2E60 |= 0x2000;
            controller_wait(12);
            gameplay_hold = ready;
            g_player_controller->request = 0;
            install_action(g_player_controller, pickup_action);
            controller_wait(240);
            state = field_802F2E60;
            triggers = scene_trigger;
            target = -0xD1622;
            view_limits_locked = ready;
            __asm__("" : : "r"(state), "r"(triggers), "r"(target) : "memory");
            triggers[94].active = 0;

            x = origin[0];
            y = origin[1];
            AT(origin, -0x2C) = ready;
            AT(origin, -0x20) = ready;
            AT(origin, -0x34) = target;
            AT(origin, -0x30) = target;
            origin[0] = target;
            AT(origin, -0x24) = 0x283D00;
            AT(origin, -0x28) = 0x283D00;
            origin[1] = 0x283D00;
            while (state & 0x7FFF) {
                field_802F2E60 = state | 0x8000;
                controller_wait(2);
                state = field_802F2E60;
            }
            view_limits_locked = 0;
            field_800BF286 = 0;
            field_801114EC = 0;
            gameplay_hold = 0;
            scene_trigger[94].active = ready;
            AT(view, 0) = 0;
            AT(view, -8) = x;
            AT(view, -4) = x;
            AT(view, 0x2C) = x;
            AT(view, 0xC) = 0;
            AT(view, 8) = y;
            AT(view, 4) = y;
            AT(view, 0x30) = y;
            while (field_802F2E60)
                controller_wait(2);
            MOVE(4, distance, speed, field_802F2E80, 0x15, geometry_offset_decrease_increase);
            sfx_play_panned(0xE8, 0, 0x3F);
            while (field_802F2E80)
                controller_wait(2);
            ADD_Y(4, -3000);
        }
        if (field_802F2EAC == ready) {
            field_802F2EAC = busy;
            MOVE(5, -0x180, 8, field_802F2EAC, 0x15, geometry_offset_decrease_increase);
            sfx_play_panned(0xE8, 0, 0x3F);
            while (field_802F2EAC)
                controller_wait(2);
            while (!field_802F2E68)
                controller_wait(2);
            field_802F2EAC = busy;
            MOVE(5, 0, 8, field_802F2EAC, 0x15, geometry_offset_increase_decrease);
            sfx_play_panned(0xE8, 0, 0x3F);
            while (field_802F2EAC)
                controller_wait(2);
            g_current_controller->arg0 = ready;
            stage_reload_pending = ready;
            g_stage_selector++;
            saved_player_health = g_player_controller->health;
            stage_reload_with_fade();
            install_action(g_player_controller, pickup_action);
        }
        controller_wait(2);
    }
}
