#include "actors.h"
#include "scene_trigger.h"
#include "action_calls.h"

extern Trigger *scene_trigger;
extern int prison_player_in_trigger(int);
extern int view_scale;
extern Actor *encounter_actor;
extern int prison_bridge_boss_active;
extern void prison_blend_trigger_zoom(void), prison_wait_for_trigger_21_exit(void);
extern short g_stage_selector, prison_802F271E;
extern byte prison_802F271C, prison_802F2710;

int prison_player_in_trigger(int i)
{
    int result = 0;
    int x = player_actor->x >> 8;
    int y = player_actor->y >> 8;
    if (scene_trigger[i].active && scene_trigger[i].y >= y &&
        y >= scene_trigger[i].y - scene_trigger[i].height &&
        x >= scene_trigger[i].x - (scene_trigger[i].width >> 1) &&
        x <= scene_trigger[i].x + (scene_trigger[i].width >> 1))
        result = 1;
    return result;
}

void prison_blend_trigger_zoom(void)
{
    /* The blend tops out at 255/256. Keep truncation on both ramps. */
    short blend = 0;
    int trigger_index = g_current_controller->arg0;
    int target_scale = *(int *)&g_current_controller->arg1;

    while (prison_player_in_trigger(trigger_index) && !prison_802F2710) {
        while (prison_player_in_trigger(trigger_index) && !prison_802F2710) {
            blend += 16;
            if (blend >= 0x100) blend = 0xFF;
            view_scale = (((0x100 - (blend & 0xFF)) << 9) + (blend & 0xFF) * target_scale) >> 8;
            controller_wait(2);
        }
        while (!prison_player_in_trigger(trigger_index) && view_scale != 0x200 && !prison_802F2710) {
            blend -= 16;
            if (blend < 0) blend = 0;
            view_scale = (((0x100 - (blend & 0xFF)) << 9) + (blend & 0xFF) * target_scale) >> 8;
            controller_wait(2);
        }
    }
    if (!prison_802F2710) view_scale = 0x200;
    prison_802F271C = 0;
    controller_exit_current();
}

void prison_wait_for_trigger_21_exit(void)
{
    prison_802F271E = 1;
    encounter_actor->flags &= ~0x20;
    while (prison_player_in_trigger(21) ||
           (scene_trigger[21].x + (scene_trigger[21].width >> 1)) << 8 < player_actor->x) {
        if (prison_bridge_boss_active)
            controller_exit_current();
        controller_wait(8);
    }
    prison_802F271E = 0;
    encounter_actor->flags &= ~0x20;
    controller_exit_current();
}

void prison_toggle_zoom_triggers(void)
{
    scene_trigger[21].active ^= 1;
    scene_trigger[22].active ^= 1;
}

void prison_start_trigger_zoom(int index)
{
    if (!prison_802F271C && !prison_802F2710) {
        prison_802F271C = 1;
        g_current_controller->arg0 = index;
        /* The zoom child reads +0x6F8 as a target scale. An unknown
         * index returns with the latch set and without a child. */
        switch (index) {
        case 20:
            *(int *)&g_current_controller->arg1 = 1024;
            break;
        case 21:
            if (!prison_802F271E && g_stage_selector < 9) {
                prison_802F271E = 1;
                controller_clone_alloc(0x15, prison_wait_for_trigger_21_exit);
            }
            *(int *)&g_current_controller->arg1 = 600;
            break;
        case 22:
            *(int *)&g_current_controller->arg1 = 600;
            break;
        case 23:
            *(int *)&g_current_controller->arg1 = 800;
            break;
        default:
            return;
        }
        controller_clone_alloc(0x15, prison_blend_trigger_zoom);
    }
}
