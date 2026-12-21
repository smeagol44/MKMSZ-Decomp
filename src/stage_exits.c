#include "resource_calls.h"
#include "action_calls.h"
#include "pickup.h"
/* Global code that touches overlay data only for the overlay of the current
 * stage: stage 4 is Prison and stage 8 is Bridge (config/pickups.tsv). */
extern Pickup prison_records[], bridge_records[];
extern byte bridge_802F221E, bridge_802F2224;
extern int bridge_802F1E64;
extern void prison_802ED57C(void), prison_802F1D34(void);
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32), controller_remove_masked(u16, u16);
extern byte field_8009F988[], field_802C1C00[], *field_80112014, field_800A4CF0[];
extern Controller *field_800C11DC, *field_801AE548;
extern short field_800C255A, field_8009FBE8;
/* Indexed views of two words of the 80111E08 block; GCC 2.7.2 then keeps the
 * original store order around the actor loads. */
extern int field_80111E18[], field_80111E08[];
extern int field_800EEC1C, field_80111E0C, field_80111E10[3], field_80111E14,
    field_8009A8DC, field_802C1AB8, stage_id;
extern void *field_80111528, *field_80111ED0;
extern u32 field_802C0FA0;
extern signed char field_800A0320;
extern byte field_800C2402;
extern Actor *field_802C1900;
extern u16 g_stage_selector;
extern void func_8000D8DC(void), award_scaled_experience(Controller *, int), camera_shake_single_tick(void);
extern int func_800672B0(void), raw_file_load(int, void *);
extern void func_80067CD0(int, int), enemy_command_interpret(void), pickup_presentation_spawn(void);
extern void func_80064D78(int), func_80067C34(void), func_8006D388(void);
typedef struct {
    byte pad[0x44];
    int field44;
} Record44;
extern Record44 *field_802ECD70;

void func_8006D694(void)
{
    int x;
    void *buffer;
    award_scaled_experience(field_800C11DC, 100);
    field_800EEC1C = 1;
    actor_set_input_map(player_actor, (int)field_8009F988);
    field_80111E18[0] = 1;
    x = field_802C1900->x;
    field_800BF308 = 1;
    field_8009FBE8 = 1;
    field_80111E0C = 8;
    field_80111E08[0] = 0;
    field_80111E10[0] = x;
    field_80111E14 = x;
    if (stage_id == 8) {
        bridge_802F1E64 = 0;
        func_80064D78(0x211);
    }
    field_800C2402 = 12;
    field_800C11DC->action = 0x503;
    g_current_controller->arg0 = (int)field_800A4CF0;
    controller_clone_alloc(0x15, func_8006D388);
    while (field_800C2402) controller_wait(2);
    g_current_controller->args[6] = 1;
    g_current_controller->args[7] = 3;
    controller_clone_alloc(0x15, camera_shake_single_tick);
    gameplay_sfx_wrapper(0x229, 0, 0x3F);
    func_80067CD0(field_802C1AB8, 7);
    field_802ECD70->field44 = 0;
    func_80067C34();
    field_8009FBE8 = 0;
    field_80111E18[0] = 0;
    field_80111E08[0] = 0;
    field_8009A8DC = 0;
    if (stage_id == 4) {
        prison_records[2].parameter &= ~0x8000;
        prison_records[2].x = field_802C1900->x;
    }
    if (stage_id == 8) {
        switch (bridge_802F221E) {
        case 1:
            g_stage_selector = 4;
            bridge_802F2224 |= 1;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[1].parameter &= ~0x8000;
            bridge_records[1].x = field_802C1900->x;
            break;
        case 2:
            g_stage_selector = 6;
            bridge_802F2224 |= 2;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[3].parameter &= ~0x8000;
            bridge_records[3].x = field_802C1900->x;
            break;
        case 3:
            g_stage_selector = 8;
            bridge_802F2224 |= 4;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[2].parameter &= ~0x8000;
            bridge_records[2].x = field_802C1900->x;
            break;
        }
        controller_wait(180);
    }
    field_802C1900->flags |= 0x20;
    if (stage_id == 4) actor_list_remove(field_802C1900, &active_actors);
    func_80067CD0(field_802C1AB8, 0);
    field_802ECD70->field44 = 0;
    func_800672B0();
    field_801AE548 = 0;
    controller_wait(4);
    controller_wait(60);
    arena_rewind(field_802C1AB8);
    if (stage_id == 4) {
        field_80112014 = field_802C1C00;
        controller_clone_alloc(0x15, func_8000D8DC);
        controller_wait(4);
        field_802C0FA0 = arena_bump_alloc(file_unpacked_size(0x90));
        raw_file_load(0x90, (void *)field_802C0FA0);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
        field_80111528 = buffer;
        raw_file_load(0x8E, buffer);
        prison_802ED57C();
        controller_clone_alloc(0x70, enemy_command_interpret);
        field_800C255A = 0;
        prison_802F1D34();
        g_stage_selector = 10;
    }
    if (stage_id == 8) {
        controller_clone_alloc(0x15, func_8000D8DC);
        controller_wait(4);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
        field_80111528 = buffer;
        raw_file_load(0x8E, buffer);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x91));
        field_80111ED0 = buffer;
        raw_file_load(0x91, buffer);
        controller_remove_masked(0x18, 0xFFFF);
        controller_clone_alloc(0x70, enemy_command_interpret);
        field_800C255A = 0;
    }
    field_800A0320 = 0;
    field_800EEC1C = 0;
    field_80111E0C = 0x40;
    controller_wait(4);
    controller_exit_current();
}
