/* Timed defeat sequence for kinds 0x12 and 0x1C at zero health. Stage 0
 * uses one pair of overlay routines, sounds and package offsets, any other
 * stage the second pair. The clone result is not used. */
#include "action_calls.h"
extern short field_800C11B2;
extern int field_802C0FF0;
extern byte field_802C1870[];
extern void sfx_restart_after_delay(void);
extern void overlay_target_802ECEEC(void);
extern void overlay_target_802EFD98(void);
extern void player_set_horizontal_velocity(byte *data, u32 velocity);
extern void sfx_play_panned(int slot, int tag, int pan);
extern int stage_id;
extern void wess_play_tagged_event_with_params(int id, int tag, int paramsAddress);
extern void wess_stop_tag(int tag);
extern void overlay_target_802ECE5C(void);
extern void overlay_target_802EFD2C(void);

void boss_scripted_defeat(void)
{
    Actor *actor;
    int event;
    u16 kind;

    actor = g_current_controller->actor;
    kind = actor->kind;
    if ((((kind == 0x12) | (kind == 0x1C)) != 0) && (g_current_controller->health == 0)) {
        wess_stop_tag(1);
        if (stage_id == 0) {
            overlay_target_802ECE5C();
            event = 0x211;
        } else {
            overlay_target_802EFD2C();
            event = 0x241;
        }
        wess_play_tagged_event_with_params(event, 1, (int)field_802C1870);
        g_current_controller->action = 0x502;
        actor->flags |= 0x8100;
        player_set_horizontal_velocity((byte *)actor, 0U);
        animation_select_stream(0U, 0x2A);
        animation_advance((byte *)actor);
        controller_wait(6);
        animation_advance((byte *)actor);
        controller_wait(6);
        animation_advance((byte *)actor);
        controller_wait(6);
        animation_advance((byte *)actor);
        controller_wait(6);
        animation_advance((byte *)actor);
        controller_wait(6);
        animation_advance((byte *)actor);
        field_800C11B2 = 2;
        if (stage_id == 0) {
            sfx_play_panned(0x3E, 0, 0x3F);
        }
        controller_wait(0x12C);
        if (stage_id == 0)
            sfx_play_panned(0x45, 3, sfx_pan_from_view());
        else
            sfx_play_panned(0x1AB, 3, sfx_pan_from_view());
        controller_wait(0x12C);
        field_800C11B2 = 1;
        actor->layer = field_802C0FF0 - 1;
        if (stage_id == 0) {
            overlay_target_802ECEEC();
        } else {
            overlay_target_802EFD98();
        }
        wess_stop_tag(1);
        if (stage_id == 0) {
            wess_play_tagged_event_with_params(0x212, 1, (int)field_802C1870);
            g_current_controller->arg0 = 0xB4;
            g_current_controller->arg1 = (struct Pickup *)0x210;
        } else {
            wess_play_tagged_event_with_params(0x242, 1, (int)field_802C1870);
            g_current_controller->arg0 = 0xB4;
            g_current_controller->arg1 = (struct Pickup *)0x23E;
        }
        controller_clone_alloc(0x15, sfx_restart_after_delay);
        animation_advance((byte *)actor);
        controller_wait(6);
        animation_advance((byte *)actor);
        controller_wait(6);
        animation_advance((byte *)actor);
        controller_wait(6);
        animation_advance((byte *)actor);
        sfx_play_panned(0x10, 0, (int)sfx_pan_from_view());
        field_800C11B2 = 0;
        for (;;)
            controller_wait(0x2710);
    }
}
