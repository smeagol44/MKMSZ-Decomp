#include "action_calls.h"
#include "target_access.h"
#include "frame_camera.h"
#include "scene_playback.h"

extern short field_801AE47C, view_limits_locked;
extern int view_height_above_floor, gameplay_hold, view_scale;
extern byte field_800B12DC[], prison_802F2710, field_800C2472;
extern Trigger *scene_trigger;
extern void effect_create_actor(int, byte *, int, int, int, int);
extern int scene_advance_frame(int);
extern void camera_shake_single_tick(void), prison_urn_burst(void), prison_player_leave_stage(void);
extern signed char sfx_pan_at_fixed_x(int);
extern int random_spread(int);

static __inline__ void start_impact(void)
{
    g_current_controller->actor = 0;
    effect_create_actor(3, field_800B12DC, player_actor->x + 0x6400U, player_actor->y - 0x4600U, 0, 0);
}

void prison_run_urn_sequence(void)
{
    short frame, i, delay;
    int sound;
    for (i = 0x169; i < 0x16D; ++i)
        scene_objects[i].frame_index = 1;
    for (i = 0x164; i < 0x166; ++i)
        scene_objects[i].frame_index = 0;
    controller_wait(10);
    if (!field_801AE47C) {
        sound = random_permille(500) == 0x8000 ? 3 : 4;
        gameplay_sfx_wrapper(sound, 0, sfx_pan_at_fixed_x(player_actor->x));
        start_impact();
        delay = 16;
        for (i = 1; i <= 20; ++i) {
            for (frame = 0x169; frame < 0x16D; ++frame)
                scene_advance_frame(frame);
            if (i == 1 || i == 10)
                gameplay_sfx_wrapper(0x230, 0, sfx_pan_at_fixed_x(player_actor->x));
            if (i == 10) {
                view_limits_locked = 0;
                gameplay_hold = 0;
                field_80111DF4.window.y = (u32)player_actor->y - view_height_above_floor -
                                           field_80111DF4.bias_y - ((u32)field_80111DF4.height << 7);
                controller_wait(10);
            }
            controller_wait((u16)delay);
            if (delay > 4) delay--;
        }
    } else {
        scene_trigger[1].flags &= ~0x200;
        for (i = 0x169; i < 0x16D; ++i)
            scene_objects[i].frame_index = 20;
        gameplay_sfx_wrapper(0x1E, 0, sfx_pan_at_fixed_x(player_actor->x));
        for (i = 0; i < 6; ++i) {
            start_impact();
            TARGET_DELAY_SLOT_AT(u32, g_current_controller->actor, 0x14) = random_spread(100000);
            TARGET_DELAY_SLOT_AT(u32, g_current_controller->actor, 0x18) = random_spread(100000);
        }
        delay = 16;
        for (i = 20; i < 55; ++i) {
            if (i < 35)
                for (frame = 0x169; frame < 0x16D; ++frame)
                    scene_advance_frame(frame);
            if (i == 20)
                gameplay_sfx_wrapper(0x230, 0, sfx_pan_at_fixed_x(player_actor->x));
            if (i == 25) {
                g_current_controller->actor = (Actor *)1;
                g_current_controller->args[6] = 2;
                g_current_controller->args[7] = 3;
                controller_clone_alloc(0x15, camera_shake_single_tick);
            }
            if (i == 31)
                controller_clone_alloc(0x15, prison_urn_burst);
            if (i == 32) {
                gameplay_sfx_wrapper(0x232, 0, 0x7F);
                g_current_controller->args[6] = 1;
                g_current_controller->args[7] = 4;
                controller_clone_alloc(0x15, camera_shake_single_tick);
            }
            if (i >= 31) {
                scene_advance_frame(0x164);
                scene_advance_frame(0x165);
            }
            if (i == 30) {
                trigger_window.x_mode = 1;
                trigger_window.min_x = 0xA1FD00;
                trigger_window.max_x = 0xA1FD00;
                trigger_window.x = 0xA1FD00;
                trigger_window.min_y = -125000;
                trigger_window.max_y = -125000;
                trigger_window.y = -125000;
                view_scale = 1100;
                prison_802F2710 = 1;
            }
            controller_wait((u16)delay);
            if (delay > 2) delay--;
        }
        field_800C2472 = 0;
        g_player_controller->saved_entry = prison_player_leave_stage;
        install_action(g_player_controller, prison_player_leave_stage);
    }
    controller_exit_current();
}
