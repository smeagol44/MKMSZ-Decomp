/* Fire God: attacks, effects, setup and defeat. */
#include "stage_sound.h"
#include "action_calls.h"
#include "target_access.h"
#include "effect_spawn.h"
#include "resource_calls.h"
#include "actors.h"

extern int wess_event_status(int);
extern void reaction_preamble(int, int, int, int);
extern void fighter_land_knockdown(void);
extern void fire_god_run_fragment(void);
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
extern void controller_wait(int ticks);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_exit_current(void);
extern void wess_play_tagged_event_with_params(int, int, int);
extern byte music_track_params[];
extern Controller *boss_controller;
extern int fire_god_voice_is_playing(void);
extern int strike_query(int, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void actor_step_with_partner(int, int);
extern void actor_remove_attachments(void);
extern void animation_skip_phase(void);
extern void fire_god_advance_effect(void);
extern byte *strike_lists_by_kind[];
extern int random_uniform(int);
extern void texture_release(int);
extern Actor *player_actor;
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void debris_tick_airborne(void);
extern void controller_remove_masked(u16, u16);
extern void emit_particles_at_snapshot(void);
extern signed char field_802C187B;
extern void track_actor_x_window(void);
extern void fire_god_emit_fragments(void);
extern void wait_for_pickup_handoff(void);
extern void fire_god_run_defeat_effect(void);
extern void camera_shake_one_tick(void);
extern void sfx_play_random_kind_sound(int base, unsigned int n, int b, int c, int d);
extern void sfx_play_panned(int slot, int arg, int value);
extern void wess_stop_tag(int tag);

void fire_god_random_effect(void)
{
    int texture;
    Controller *c = g_current_controller;
    c->arg0 = c->actor->x;
    c->arg1 = (struct Pickup *)c->actor->y;
    c->args[0] = c->actor->z;
    spawn_effect_from_args(12, 16, 20, 50, 58, &texture, 0x57AB4);
    switch (random_uniform(4) - 1) {
    case 0: animation_select_stream(1, 16); break;
    case 1: animation_select_stream(1, 17); break;
    default: animation_select_stream(1, 18); break;
    }
    animation_play_phase(3);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

int fire_god_voice_is_playing(void)
{
    /* All five calls execute even if an earlier one returned 3. */
    int found = wess_event_status(0x164) == 3;
    if (wess_event_status(0x165) == 3) found = 1;
    if (wess_event_status(0x166) == 3) found = 1;
    if (wess_event_status(0x167) == 3) found = 1;
    if (wess_event_status(0x168) == 3) found = 1;
    return found;
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void fire_god_grab_release(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    sfx_play_kind_sound(0xC, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, 0, 0, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(temp_s0, 0x56666, -0x3C28F, 0x7851, 0xFFF, -1);
    fighter_land_knockdown();
}

void fire_god_advance(void)
{
    int result = 0x4000;
    int i, j;
    Controller *saved;
    action_begin(g_current_controller->actor);
    if (!fire_god_voice_is_playing()) sfx_play_random_sound(0x164, 5, 0, sfx_pan_from_view());
    animation_select_stream(1, 2);
    animation_play_phase(5);
    controller_clone_alloc(0x800, fire_god_advance_effect)->field680 = (u32)g_current_controller;
    controller_wait(2);
    gameplay_sfx_wrapper(0x153, 0, sfx_pan_from_view());
    saved = g_current_controller;
    g_current_controller = saved->attachment->owner;
    animation_select_stream(1, 3);
    g_current_controller = saved;
    for (i = 0; i < 20; i++) {
        actor_step_with_partner(0x5C00, 0);
        for (j = 0; j < 2; j++) {
            if (result == 0x4000)
                result = (u16)strike_query(*(int *)(strike_lists_by_kind[g_current_controller->actor->kind] + 0x38), 0);
            if (result == 0x8000) break;
            controller_wait(1);
        }
        if (result == 0x8000) break;
    }
    if (result == 0x8000) {
        for (i = 0; i < 6; i++) {
            actor_step_with_partner(0x5C00, 0);
            controller_wait(4);
        }
    }
    actor_remove_attachments();
    animation_select_second_phase(0x43);
    animation_skip_phase();
    animation_play_phase(5);
}

void fire_god_advance_effect(void)
{
    int texture;
    Controller *owner = (Controller *)g_current_controller->field680;
    spawn_effect_from_actor(g_current_controller->actor->kind, 3, 70, 100, 40, &texture, 0x57A30);
    owner->attachment = g_current_controller->actor;
    g_current_controller->actor->owner = g_current_controller;
    g_current_controller->actor->owned_texture = texture;
    if (g_current_controller->args[1] == 0x10)
        g_current_controller->actor->x -= 0x5C00;
    else
        g_current_controller->actor->x += 0x5C00;
    animation_select_stream(1, 3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5000);
}

void fire_god_run_fragment(void)
{
    int texture;
    int vx, vy;
    spawn_effect_from_actor(12, 19, 0, 48, 48, &texture, 0x57A30);
    g_current_controller->args[4] = (u32)debris_tick_airborne;
    g_current_controller->field684 = (Controller *)(g_current_controller->actor->y + 0x5A00);
    if (g_current_controller->field680 == -1)
        g_current_controller->actor->render |= 0x10;
    else
        g_current_controller->actor->render &= ~0x10;
    vx = (random_uniform(0x30000) + 0x8000) * (int)g_current_controller->field680;
    vy = -0x70000 - random_uniform(0x70000);
    animation_select_stream(1, 19);
    animation_advance((byte *)g_current_controller->actor);
    g_current_controller->airborne_ticks = 1;
    player_set_horizontal_velocity((byte *)g_current_controller->actor, vx);
    g_current_controller->actor->velocity_y = vy;
    controller_wait(4);
    animation_select_second_phase(0x54);
    animation_play_phase(3);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

/* +680 is a signed direction here. Re-read the parent after each
 * allocation, then publish its actor in the delay slot of the wait. */
void fire_god_emit_fragments(void)
{
    int i;
    register Controller *child __asm__("$5");
    Controller *owner;
    for (i = 0; i < 10; i++) {
        child = controller_clone_alloc(0x15, fire_god_run_fragment);
        owner = g_current_controller;
        TARGET_AT(int, child, 0x680) = -1;
        TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = owner->actor;
        controller_wait(2);
        child = controller_clone_alloc(0x15, fire_god_run_fragment);
        owner = g_current_controller;
        TARGET_AT(int, child, 0x680) = 1;
        TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = owner->actor;
        controller_wait(2);
    }
    controller_exit_current();
}

void fire_god_run_defeat(void)
{
    Actor *actor;
    Controller *owner;
    register Controller *emitter __asm__("$4");
    int repeats;
    int pulses;

    actor = g_current_controller->actor;
    controller_clone_alloc(0x15, wait_for_pickup_handoff);
    controller_remove_masked(0x51U, 0xFFFFU);

    /* The second child keeps a slot address across waits.
     * It can still read this actor after removal. See omega13-ice.md. */
    g_current_controller->arg0 = 1000;
    g_current_controller->args[0] = 0xFFFE0000;
    g_current_controller->arg1 = (struct Pickup *)actor;
    g_current_controller->args[1] = 0x20000;
    controller_clone_alloc(0x15, track_actor_x_window);

    wess_stop_tag(1);
    *(int *)music_track_params = 0x100;
    field_802C187B = 1;
    wess_play_tagged_event_with_params(0x22F, 1, (int)music_track_params);
    action_begin(actor);
    sfx_play_random_sound(0x14B, 2U, 0, sfx_pan_from_view());
    animation_select_stream(0U, 0x21);
    animation_play_phase(2U);
    sfx_play_panned(0x144, 0, sfx_pan_from_view());
    repeats = 0;
    do {
        animation_select_stream(1U, 4);
        animation_play_phase(4U);
        sfx_play_random_kind_sound(2, 4, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
        repeats += 1;
    } while (repeats < 4);
    sfx_play_panned(0x15E, 0, sfx_pan_from_view());
    sfx_play_kind_sound(12, 0, sfx_pan_from_view(), g_current_controller->actor->kind);

    /* The first two writes issue in the following waits. Never put a
     * guard around a failed clone. The guest still attempts the store. */
    pulses = 0;
    controller_wait(1);
    TARGET_DELAY_SLOT_AT(int, controller_clone_alloc(0x15, fire_god_run_defeat_effect), 0x680) = -0x5000;
    controller_wait(1);
    TARGET_DELAY_SLOT_AT(int, controller_clone_alloc(0x15, fire_god_run_defeat_effect), 0x680) = -0x2800;
    controller_wait(1);
    TARGET_AT(int, controller_clone_alloc(0x15, fire_god_run_defeat_effect), 0x680) = -0x7800;
    do {
        animation_select_stream(1U, 4);
        animation_play_phase(4U);
        pulses += 1;
    } while (pulses < 5);
    sfx_play_panned(0x16D, 0, sfx_pan_from_view());

    TARGET_DELAY_SLOT_AT(Actor *, controller_clone_alloc(0x15, fire_god_emit_fragments), 0x6E0) =
        g_current_controller->actor;

    /* The emitter takes its coordinates from this controller once.
     * Its particles separately inherit the actor for the facing bit. */
    emitter = controller_clone_alloc(0x28, emit_particles_at_snapshot);
    owner = g_current_controller;
    TARGET_AT(u32, emitter, 0x680) = 14;
    TARGET_AT(int, emitter, 0x688) = -0xA00;
    TARGET_DELAY_SLOT_AT(Controller *, emitter, 0x684) = owner;

    camera_shake_one_tick();
    animation_select_stream(1U, 5);
    animation_play_phase(10);
    camera_shake_one_tick();
    sfx_stop_descriptor(0x144);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void fire_boss_clamp_player(void)
{
    for (;;) {
        if (player_actor->x > 0x35900) player_actor->x = 0x35900;
        if (player_actor->x < -0x2CF00) player_actor->x = -0x2CF00;
        controller_wait(2);
    }
}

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

void fire_boss_music_and_target(void)
{
    Controller *c;
    controller_wait(60);
    *(int *)music_track_params = 0x100;
    music_track_params[11] = 1;
    wess_play_tagged_event_with_params(0x22E, 1, (int)music_track_params);
    while (!(c = controller_find_masked(2, 0xFFFF)))
        controller_wait(2);
    boss_controller = c;
    controller_exit_current();
}
