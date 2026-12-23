#include "resource_calls.h"
#include "actors.h"

extern Controller *controller_clone_alloc(int type, Process entry);
extern int raw_file_load(int id, void *dst);
extern u32 arena_bump_alloc(u32 size);
extern void launch_texture_groups(int);
extern void scene_play_frames_loop(void);
extern void func_802EE34C(void);
extern void fire_boss_clamp_player(void);
extern void func_802EDCE0(void);
extern void fire_boss_music_and_target(void);
extern void boss_wait_for_defeat(void);
extern int view_position_y;
extern int view_divisor;
extern int stage_id;
extern int stage_view_mode;
extern int view_scale;
extern int stage_lower_bound;
extern byte *pickup_resources;
extern byte *field_800C25B4;
extern int *stage_texture_package;
extern byte scene_block_active[];
extern byte scene_floor_active[];
extern int scene_object_count;
typedef struct { byte pad[0x3A]; short frame_count; byte pad3C[0xC]; } Region;
extern Region *scene_objects;
extern int fire_boss_route;
extern byte field_800A43EC[];

void fire_boss_setup(void)
{
    int i;
    byte *p;
    int one;
    view_position_y = 0xFFFF0000;
    view_divisor = 0x100;
    stage_id = 5;
    stage_view_mode = 2;
    view_scale = 600;
    stage_lower_bound = 0x7FF00000;
    pickup_resources = 0;
    field_800C25B4 = (byte *)arena_bump_alloc(file_unpacked_size(0x21));
    raw_file_load(0x21, field_800C25B4);
    if (*stage_texture_package > 0) launch_texture_groups(0);
    one = 1;
    p = scene_block_active;
    for (i = 255; i >= 0; i--) p[i] = one;
    one = 1;
    p = scene_floor_active;
    for (i = 255; i >= 0; i--) p[i] = one;
    for (i = 0; i < scene_object_count; i++) {
        if (scene_objects[i].frame_count > 0) {
            g_current_controller->args[6] = i;
            controller_clone_alloc(0x15, scene_play_frames_loop);
        }
    }
    controller_clone_alloc(0x1E, func_802EE34C);
    controller_clone_alloc(0x50, fire_boss_clamp_player);
    fire_boss_route = 1;
    g_current_controller->arg0 = (int)field_800A43EC;
    controller_clone_alloc(0x15, func_802EDCE0);
    controller_clone_alloc(0x15, fire_boss_music_and_target);
    controller_clone_alloc(0x50, boss_wait_for_defeat);
}
