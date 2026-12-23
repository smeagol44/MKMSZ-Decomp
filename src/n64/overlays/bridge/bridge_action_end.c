#include "resource_calls.h"
#include "action_calls.h"
#include "experience.h"
#include "pickup.h"

typedef struct {
    byte pad[0x38];
    short flags;
    byte pad3A[0xA];
    int frame_index;
} BridgePart;

extern BridgePart *field_801AE460;
extern Actor *field_802C19C8;
extern Controller *bridge_802F2228, *field_801AE548;
extern Pickup bridge_records[];
extern int bridge_802F1E64, bridge_802F2214;
extern byte bridge_802F2224, field_802C0C80;
extern u16 g_stage_selector;
extern void *field_80111528, *field_80111ED0;
extern signed char field_800A0320;
extern short field_800C255A;
extern void sfx_stop_descriptor(int), sfx_play_panned(int, int, int);
extern void scene_select_pose_stream(byte *, int), scene_play_poses_forward(void);
extern void camera_shake_single_tick(void), pickup_presentation_spawn(void);
extern void controller_remove_masked(u16, u16);
extern void draw_load_wait_text(void), enemy_command_interpret(void);
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern int raw_file_load(int, void *);

void bridge_boss_defeated(void)
{
    int i;
    int mode;
    void *buffer;

    award_scaled_experience(bridge_802F2228, 100);
    sfx_stop_descriptor(0x21C);
    bridge_802F1E64 = 0;
    bridge_802F2228->action = 0x503;
    sfx_play_panned(0x220, 0, 0x40);
    mode = 7;
    for (i = 18; i >= 0; i--)
        field_801AE460[i].flags = mode;
    field_801AE460->frame_index = 0;
    if (field_802C19C8->render & 0x10)
        scene_select_pose_stream((byte *)bridge_802F2214, 11);
    else
        scene_select_pose_stream((byte *)bridge_802F2214, 12);
    scene_play_poses_forward();
    sfx_play_panned(0x226, 0, 0x40);
    g_current_controller->args[6] = 1;
    g_current_controller->args[7] = 3;
    controller_clone_alloc(0x15, camera_shake_single_tick);

    field_802C0C80 = 0;
    field_801AE548 = 0;
    g_stage_selector = 10;
    bridge_802F2224 |= 8;
    sfx_play_panned(0x3B, 0, 0x40);
    controller_clone_alloc(0x15, pickup_presentation_spawn);
    controller_wait(180);
    /* Only now enable record 0 and set its X from the actor. */
    bridge_records[0].parameter &= ~0x8000;
    bridge_records[0].x = field_802C19C8->x;
    controller_remove_masked(0x18, 0xFFFF);
    controller_wait(60);

    arena_rewind(bridge_802F2214);
    controller_clone_alloc(0x15, draw_load_wait_text);
    controller_wait(4);
    buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
    field_80111528 = buffer;
    raw_file_load(0x8E, buffer);
    buffer = (void *)arena_bump_alloc(file_unpacked_size(0x91));
    field_80111ED0 = buffer;
    raw_file_load(0x91, buffer);
    controller_clone_alloc(0x70, enemy_command_interpret);
    field_800A0320 = 0;
    field_800C255A = 0;
    controller_wait(4);
    controller_exit_current();
}
