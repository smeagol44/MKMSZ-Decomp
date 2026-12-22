#include "action_calls.h"
extern short field_800C11B2;
extern int field_802C0FF0;
extern byte field_802C1870[];
extern void func_800334F4(void);
extern void overlay_target_802ECEEC(void);
extern void overlay_target_802EFD98(void);
extern void player_set_horizontal_velocity(byte *data, u32 velocity);
extern void sfx_play_panned(int slot, int tag, int pan);
extern int stage_id;
extern void wess_play_tagged_event_with_params(int id, int tag, int paramsAddress);
extern void wess_stop_tag(int tag);
extern void func_802ECE5C(void);
extern void func_802EFD2C(void);

void func_80056A8C(void)
{
    Actor *temp_s0;
    int var_a0;
    int var_a0_2;
    signed char var_v0;
    struct Pickup *var_v1;
    u16 temp_v0;

    temp_s0 = g_current_controller->actor;
    temp_v0 = temp_s0->field78;
    if ((((temp_v0 == 0x12) | (temp_v0 == 0x1C)) != 0) && (g_current_controller->field654 == 0)) {
        wess_stop_tag(1);
        if (stage_id == 0) {
            func_802ECE5C();
            var_a0 = 0x211;
        } else {
            func_802EFD2C();
            var_a0 = 0x241;
        }
        wess_play_tagged_event_with_params(var_a0, 1, (int) field_802C1870);
        g_current_controller->action = 0x502;
        temp_s0->flags |= 0x8100;
        player_set_horizontal_velocity((byte *) temp_s0, 0U);
        animation_select_stream(0U, 0x2A);
        animation_advance((byte *) temp_s0);
        controller_wait(6);
        animation_advance((byte *) temp_s0);
        controller_wait(6);
        animation_advance((byte *) temp_s0);
        controller_wait(6);
        animation_advance((byte *) temp_s0);
        controller_wait(6);
        animation_advance((byte *) temp_s0);
        controller_wait(6);
        animation_advance((byte *) temp_s0);
        field_800C11B2 = 2;
        if (stage_id == 0) {
            sfx_play_panned(0x3E, 0, 0x3F);
        }
        controller_wait(0x12C);
        if (stage_id == 0)
            sfx_play_panned(0x45, 3, func_80064FA4());
        else
            sfx_play_panned(0x1AB, 3, func_80064FA4());
        controller_wait(0x12C);
        field_800C11B2 = 1;
        temp_s0->layer = field_802C0FF0 - 1;
        if (stage_id == 0) {
            overlay_target_802ECEEC();
        } else {
            overlay_target_802EFD98();
        }
        wess_stop_tag(1);
        if (stage_id == 0) {
            wess_play_tagged_event_with_params(0x212, 1, (int) field_802C1870);
            g_current_controller->arg0 = 0xB4;
            g_current_controller->records = (struct Pickup *)0x210;
        } else {
            wess_play_tagged_event_with_params(0x242, 1, (int) field_802C1870);
            g_current_controller->arg0 = 0xB4;
            g_current_controller->records = (struct Pickup *)0x23E;
        }
        controller_clone_alloc(0x15, func_800334F4);
        animation_advance((byte *) temp_s0);
        controller_wait(6);
        animation_advance((byte *) temp_s0);
        controller_wait(6);
        animation_advance((byte *) temp_s0);
        controller_wait(6);
        animation_advance((byte *) temp_s0);
        sfx_play_panned(0x10, 0, (int) func_80064FA4());
        field_800C11B2 = 0;
loop_19:
        controller_wait(0x2710);
        goto loop_19;
    }
}
