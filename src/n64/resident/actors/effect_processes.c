#include "stage_sound.h"
#include "action_calls.h"
#include "restart.h"
extern void animation_skip_phase(void), animation_play_secondary(u16, short), actor_apply_local_displacement(byte *, int, int);
extern void launch_staged_projectile(Process), action_begin_by_mode(int, int, int, Actor *);
extern void wess_stop_sequence(int), special_fall_after_air_special(void), special_ice_shot_flight(void), special_ice_impact(void);
extern int wess_tag_status(int);
extern byte input_map_vertical_jump[];
extern int mirror_frame_ticks, field_800A1604, effect_spawn_x, effect_spawn_y;
extern short ice_direction;
extern byte field_802C1B88[];

void special_air_ice_shot(void)
{
    Actor *actor = g_current_controller->actor;
    Actor *saved;
    if (controller_find_masked(0x700, 0xFFFF)) action_exit(g_current_controller->actor);
    if (g_current_controller->action == 0x20) action_exit(g_current_controller->actor);
    if (g_current_controller->mana < 0x20) {
        special_lock = 0;
        actor_set_input_map(actor, (int)input_map_vertical_jump);
        RESUME_WITH_TARGET(special_fall_after_air_special);
    }
    g_current_controller->mana -= 0x20;
    action_begin_by_mode(0, 0x20, 0, actor);
    special_lock = 1;
    animation_play_secondary(4, 12);
    effect_spawn_x = 0x7000;
    effect_spawn_y = 0x55F0;
    if (wess_tag_status(7) == 3) wess_stop_sequence(7);
    sfx_play_tagged(0, 7, sfx_pan_from_view(), field_802C1B88);
    field_800A1604 = 0;
    mirror_frame_ticks = 2;
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->arg0 = g_current_controller->actor->x - 0x2A00;
    else
        g_current_controller->arg0 = g_current_controller->actor->x + 0x2A00;
    g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y + 0x2D00);
    g_current_controller->args[0] = g_current_controller->actor->z;
    controller_clone_alloc(0x100, special_ice_impact);
    actor_apply_local_displacement((byte *)g_current_controller->attachment, 0xC0, 0x38);
    saved = g_current_controller->actor;
    g_current_controller->actor = (Actor *)g_current_controller->args[6];
    animation_advance((byte *)g_current_controller->actor);
    ice_direction = 0;
    g_current_controller->actor = saved;
    launch_staged_projectile(special_ice_shot_flight);
    animation_select_stream(1, 12);
    animation_skip_phase();
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(4);
    special_lock = 0;
    actor_set_input_map(actor, (int)input_map_vertical_jump);
    RESUME_WITH_TARGET(special_fall_after_air_special);
}

extern void actor_render_descriptor_bind(Actor *, u32 *);
extern int palette_acquire(byte *, short, short);
extern int texture_acquire(short, short);
extern void actor_align_animation_helper(Actor *, Actor *), actor_apply_frozen_palette(Actor *);
extern void special_ice_clone_shatter(void), special_ice_clone_shake(int);
extern int special_ice_clone_test_contact(void);
extern int field_800B8CE0;
extern byte *player_package;

void special_ice_clone_process(void)
{
    byte *base = player_package;
    Actor *source = g_current_controller->actor;
    int palette = palette_acquire(base + 0x45954, 0x100, 0);
    Actor *copy;
    Actor *actor;
    short i;
    g_current_controller->field680 = source->tag;
    animation_select_stream(0, 0);
    actor_from_selector((u32 *)base, 0, base, 1);
    copy = g_current_controller->actor;
    actor_align_animation_helper(g_player_controller->actor, copy);
    copy->z = g_player_controller->actor->z;
    copy->render = g_player_controller->actor->render;
    copy->kind = g_player_controller->actor->kind;
    field_800B8CE0 = texture_acquire(0x80, 0x80);
    if (field_800B8CE0 < 0) controller_exit_current();
    g_current_controller->actor->texture_copy = field_800B8CE0;
    g_current_controller->floor_y = 0;
    g_current_controller->actor->path_id = 0;
    g_current_controller->actor->velocity_x = 0;
    g_current_controller->actor->velocity_y = 0;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->body_height = 0x6E;
    actor = g_current_controller->actor;
    actor->palette = palette - 0x80;
    g_current_controller->actor->acceleration_y = 0x7851;
    actor_apply_frozen_palette(actor);
    actor_list_insert(copy, &active_actors);
    actor_render_descriptor_bind(copy, source->descriptor);
    g_current_controller->arg0 = g_current_controller->actor->x;
    g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y + 0x5000);
    g_current_controller->args[0] = g_current_controller->actor->z;
    controller_clone_alloc(0x100, special_ice_impact);
    g_current_controller->args[6] = 10;
    do {
        actor_apply_local_displacement((byte *)copy, -3, 0);
        controller_wait(1);
    } while (--g_current_controller->args[6]);
    i = 0x2A;
    do {
        controller_wait(1);
        if ((u16)special_ice_clone_test_contact() == 0x8000) RESUME(special_ice_clone_shatter);
    } while (--i > 0);
    special_ice_clone_shake(6);
    RESUME_WITH_TARGET(special_ice_clone_shatter);
}
