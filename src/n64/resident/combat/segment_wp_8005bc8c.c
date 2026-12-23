#include "action_calls.h"
#include "paired_animation.h"
extern void actor_remove_attachments(void), actor_apply_normal_palette(void), combo_finish(void);

extern short field_802ECCC8;
extern short field_800C11B4;
extern short field_802E83E0;
extern short field_800A15B8[];
void throw_prepare_ground_pair(Actor *a)
{
    Controller *saved, *c;
    action_begin(a);
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    sfx_play_kind_sound(11, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    field_802E83E0 = 0x300;
    if (field_802C194C != g_player_controller)
        g_current_controller->args[7] = (u32)throw_resolve_target_stream(0, 0x26);
    else
        g_current_controller->args[7] = (u32)throw_resolve_target_stream(1, field_800A15B8[a->kind]);
    g_current_controller->args[6] = (u32)field_802C194C->actor;
    animation_select_stream(0, THROW_START_SLOT);
    actor_remove_attachments();
    saved = g_current_controller;
    c = field_802C194C;
    saved->opponent = c;
    saved->opponent_actor = c->actor;
    c->actor->flags |= 0x100;
    g_current_controller = c;
    actor_face_opponent(c->actor);
    actor_apply_normal_palette();
    combo_finish();
    g_current_controller->actor->flags &= ~0x20;
    actor_remove_attachments();
    g_current_controller->opponent = saved;
    g_current_controller->opponent_actor = saved->actor;
    g_current_controller = saved;
    field_800BF308 = 1;
    throw_hold_partner(ACTION_HELD);
}
