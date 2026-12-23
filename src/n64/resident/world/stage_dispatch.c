#include "resource_calls.h"
#include "stage_storage.h"
#include "action_calls.h"
extern int D_8009FBEC;
extern int stage_min_x;
extern int D_800C1F64;
extern int stage_max_x;
extern void controller_remove_masked(u16, u16);
extern byte field_8009A8AC[];
extern int prison_bridge_boss_active;
extern int field_8009A91C;
extern short input_tape_mode;
extern int field_8009F718;
extern int backdrop_hidden;
extern short scripted_uppercut_state;
extern int gameplay_hold;
extern Controller *field_802909E0;
extern int stage_lower_bound;
extern byte bridge_boss_active;
extern short gameplay_started;
extern unsigned char decode_memory[];
extern short floor_ice_active;
extern void stage_start_ending(void);
extern void stage_start_temple(void);
extern void stage_start_earth(void);
extern void stage_start_wind(void);
extern void stage_start_water(void);
extern void stage_start_prison(void);
extern void stage_start_fire(void);
extern void stage_start_fire_god_room(void);
extern void stage_start_bridge(void);
extern void demo_playback_process(void);
extern void stage_color_stub(int, int, int);
extern void palette_cache_reset(void);
extern int stage_id;
extern void debug_start_character_menu(void);
extern void stage_start_fortress(void);
extern int field_8009F714;
extern int stage_min_y;
extern short field_80111FB8;
extern int pickup_y_max;
extern int pickup_y_min;

void dispatch_stage_loader(void)
{
    stage_color_stub(0, 255, 0);
    decode_buffer = decode_memory;
    controller_remove_masked(0U, 0U);
    field_8009A91C = 1;
    field_8009F718 = 4;
    field_8009F714 = 4;
    pickup_y_min = 0xBB8;
    pickup_y_max = 0x5208;
    D_8009FBEC = 1;
    gameplay_started = 0;
    gameplay_hold = 0;
    prison_bridge_boss_active = 0;
    bridge_boss_active = 0;
    field_80111FB8 = 0;
    scripted_uppercut_state = 0;
    field_802909E0 = 0;
    backdrop_hidden = 0;
    floor_ice_active = 0;
    stage_min_y = 0x80010000;
    stage_lower_bound = 0x7FFF0000;
    stage_min_x = 0x80010000;
    stage_max_x = 0x7FFF0000;
    trigger_window_min_y = 0x80010000;
    trigger_window_max_y = 0x7FFF0000;
    trigger_window_min_x[0] = 0x80010000;
    trigger_window_max_x = 0x7FFF0000;
    palette_cache_reset();
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    if (input_tape_mode != 0) {
        controller_clone_alloc(0x15, demo_playback_process);
    }
    stage_color_stub(0, 0, 255);
    if (stage_id < 0) {
        stage_id = -stage_id;
    }
    switch (stage_id) {
    case 0: controller_clone_alloc(0x15, stage_start_temple); break;
    case 1: controller_clone_alloc(0x15, stage_start_wind); break;
    case 3: controller_clone_alloc(0x15, stage_start_earth); break;
    case 4: controller_clone_alloc(0x15, stage_start_prison); break;
    case 2: controller_clone_alloc(0x15, stage_start_water); break;
    case 5: controller_clone_alloc(0x15, stage_start_fire); break;
    case 8: controller_clone_alloc(0x15, stage_start_bridge); break;
    case 9: controller_clone_alloc(0x15, stage_start_fortress); break;
    case 11: controller_clone_alloc(0x15, stage_start_ending); break;
    case 10:
        if (D_800C1F64 < 0) controller_clone_alloc(0x15, debug_start_character_menu);
        else controller_clone_alloc(0x15, stage_start_fire_god_room);
        break;
    case 7: controller_clone_alloc(0x15, stage_start_fire_god_room); break;
    }
    stage_color_stub(255, 0, 255);
    controller_exit_current();
}
