#include "resource_calls.h"
#include "stage_storage.h"
#include "action_calls.h"
extern int D_8009FBEC;
extern int D_800BF2E0;
extern int D_800C1F64;
extern int D_801AE43C;
extern void controller_remove_masked(u16, u16);
extern byte field_8009A8AC[];
extern int field_8009A8DC;
extern int field_8009A91C;
extern short field_8009AFF6;
extern int field_8009F718;
extern int field_8009FBF0;
extern short field_800C11B2;
extern int field_800EEC1C;
extern Controller *field_802909E0;
extern int stage_lower_bound;
extern byte field_802C0C80;
extern short field_802C1A04;
extern unsigned char field_802C1C00[];
extern short field_802E7DE8;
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
extern int field_800C11FC;
extern short field_80111FB8;
extern int pickup_y_max;
extern int pickup_y_min;

void dispatch_stage_loader(void)
{
    stage_color_stub(0, 255, 0);
    field_80112014 = field_802C1C00;
    controller_remove_masked(0U, 0U);
    field_8009A91C = 1;
    field_8009F718 = 4;
    field_8009F714 = 4;
    pickup_y_min = 0xBB8;
    pickup_y_max = 0x5208;
    D_8009FBEC = 1;
    field_802C1A04 = 0;
    field_800EEC1C = 0;
    field_8009A8DC = 0;
    field_802C0C80 = 0;
    field_80111FB8 = 0;
    field_800C11B2 = 0;
    field_802909E0 = 0;
    field_8009FBF0 = 0;
    field_802E7DE8 = 0;
    field_800C11FC = 0x80010000;
    stage_lower_bound = 0x7FFF0000;
    D_800BF2E0 = 0x80010000;
    D_801AE43C = 0x7FFF0000;
    field_80111E1C = 0x80010000;
    field_80111E20 = 0x7FFF0000;
    field_80111E10[0] = 0x80010000;
    field_80111E14 = 0x7FFF0000;
    palette_cache_reset();
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    if (field_8009AFF6 != 0) {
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
