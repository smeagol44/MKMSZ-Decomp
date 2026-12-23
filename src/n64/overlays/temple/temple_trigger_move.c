#include "action_calls.h"
#include "scene_trigger.h"

typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;

extern short view_limits_locked;
extern short field_800BF286;
extern int gameplay_hold;
extern short field_801114EC;
extern Region *scene_objects;
extern void sfx_play_panned(int slot, int arg, int value);
extern void temple_watch_exit_triggers(void);
extern short g_stage_selector;
extern void pickup_action(void);
extern u16 pickup_state;
extern Trigger *scene_trigger;
extern Trigger *scene_blocks;

void temple_move_map_trigger_regions(void)
{
    /* The horizontal scratch coordinate becomes the step counter. */
    int x, y, half, old_x, old_y;
    u16 action;

    for (;;) {
        controller_wait(6);
        if (!(scene_trigger->flags & 0x80) || !scene_trigger->active)
            continue;
        x = g_player_controller->actor->x >> 8;
        y = g_player_controller->actor->y >> 8;
        if (y > scene_trigger->y || y < (int)((u32)scene_trigger->y - scene_trigger->height))
            continue;
        half = scene_trigger->width >> 1;
        if (x < (int)((u32)scene_trigger->x - half) || x > (int)((u32)scene_trigger->x + half))
            continue;
        if (!(player_actor->render & 0x10))
            continue;
        action = g_player_controller->action;
        if (action != 0x303 && action != 0x30C)
            continue;
        if (action != 0x30C) {
            if (action == 0x303 && (*g_player_controller->input & 2)) {
                pickup_state = 0x30C;
                g_player_controller->request = 0x16;
                install_action(g_player_controller, pickup_action);
            }
            continue;
        }
        controller_wait(12);
        scene_trigger->flags &= ~0x80;
        old_x = trigger_window.x;
        old_y = trigger_window.y;
        view_limits_locked = 1;
        gameplay_hold = 1;
        trigger_window.x_mode = 1;
        trigger_window.x = trigger_window.max_x = trigger_window.min_x = -0xD8000;
        trigger_window.y_mode = 1;
        trigger_window.y = trigger_window.min_y = trigger_window.max_y = -0xB3A00;
        g_player_controller->request = 0;
        install_action(g_player_controller, pickup_action);
        sfx_play_panned(0x38, 0, 0x3F);
        for (x = 0; x < 10; x++) {
            scene_blocks[16].y -= 14U;
            scene_objects[296].y -= 14U;
            scene_objects[330].y -= 14U;
            controller_wait(4);
        }
        scene_blocks[16].y -= 730U;
        scene_objects[296].y -= 730U;
        scene_objects[330].y -= 730U;
        controller_wait(60);
        view_limits_locked = 0;
        trigger_window.x_mode = 0;
        field_800BF286 = 0;
        trigger_window.x = trigger_window.max_x = trigger_window.min_x = old_x;
        trigger_window.y_mode = 0;
        field_801114EC = 0;
        trigger_window.y = trigger_window.min_y = trigger_window.max_y = old_y;
        gameplay_hold = 0;
        controller_clone_alloc(0x15, temple_watch_exit_triggers);
        g_stage_selector = 5;
        controller_exit_current();
    }
}
