/* Reactions of a fighter that an attacker holds or throws. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "restart.h"
#include "target_access.h"
#include "floor_search.h"
#include "actors.h"

extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void fighter_land_knockdown(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void reaction_preamble(int, int, int, int);
extern void camera_shake_one_tick(void);
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
extern void actor_flip_facing(byte *actor);
extern void actor_prioritize_current_draw(void);
extern void throw_victim_slide_out(void);
extern void hit_spawn_blood(void);
extern void reaction_air_low_launch(void);
extern void reaction_held_stagger(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void call_800328FC_live_a0(void);
extern Process field_800A1540[];
extern void animation_seek_before_terminator(void);
extern void hit_blood_start(void);
extern int controller_opponent_side(Controller *);
extern FloorSearchRow *scene_floors;
extern signed char sfx_pan_from_view(void);
extern void animation_play_phase(u16);
extern void controller_wait(int);
extern void gameplay_sfx_wrapper(int, int, int);
void animation_step_primary_at_word(u16 words, short index);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void animation_play_primary(u16 ticks, short index);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void action_exit(Actor *);
extern void fighter_land_hard(void);
extern byte D_802F535C[];
extern void actor_remove_attachments(void);
extern void actor_apply_normal_palette(void);
extern void combo_finish(void);
extern short field_802ECCC8;
extern short field_800C11B4;
extern short separation_pause;
extern short field_800A15B8[];
extern void effect_fall_mirrored_pair(void);
extern void controller_remove_masked(u16 type, u16 mask);
extern byte *animation_select_stream(u16 bank, short index);
extern void fighter_place_on_floor(void);
extern int animation_advance(byte *);
extern void actor_face_opponent(Actor *actor);
extern void fighter_land_vertical_jump(void);
extern void fighter_get_up_stub(void);
extern void fighter_fall_and_recover(void);

void throw_victim_slammed(void)
{
    gameplay_sfx_wrapper(0x23, 0, sfx_pan_from_view());
    animation_step_primary_at_word(5, 0x1E);
    controller_wait(8);
    animation_step_primary_at_word(7, 0x1E);
    for (;;) controller_wait(0x100);
}

void reaction_thrown_into_background(void)
{
    int i, flag;
    sfx_play_kind_sound(12, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    flag = 0;
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, effect_fall_mirrored_pair);
    g_current_controller->airborne_ticks = 1;
    g_current_controller->action = 0x504;
    g_current_controller->control_flags |= 4;
    g_current_controller->actor->flags &= ~0x10;
    if (g_current_controller->actor->render & 0x10)
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0x14000);
    else
        player_set_horizontal_velocity((byte *)g_current_controller->actor, -0x14000);
    g_current_controller->actor->velocity_y = -0x100000;
    animation_select_stream(0, 30);
    animation_rate_init(4);
    for (i = 0; i < 100; i++) {
        animation_rate_advance();
        controller_wait(1);
        g_current_controller->actor->velocity_y += 0xC000;
        if (((int)g_current_controller->actor->velocity_y > 0) & !flag) {
            g_current_controller->actor->z += 0x3C00;
            g_current_controller->actor->layer += 13;
            flag = 1;
        }
    }
    actor_clear_motion(g_current_controller->actor);
    controller_remove_masked(0x70, 0xFFFF);
    g_current_controller->type = 0x15;
    for (;;) controller_wait(1);
}

void reaction_wait_for_replacement(void) {
    for (;;) controller_wait(1);
}

void reaction_overlay_effect(void)
{
    Actor *a = g_current_controller->actor;
    int i;
    int x = a->x;
    g_current_controller->args[6] = (a->render & 0x10) ? x - 1 : x + 1;
    reaction_preamble(2, 0, 0, 0);
    gameplay_sfx_wrapper(0xC7, 0, sfx_pan_from_view());
    g_current_controller->arg0 = 3;
    g_current_controller->arg1 = (struct Pickup *)g_current_controller->actor;
    controller_clone_alloc(0x15, (Process)D_802F535C);
    if (!g_current_controller->airborne_ticks) {
        animation_play_primary(2, 0x20);
    } else {
        for (i = 0; i < 3; i++) {
            controller_wait(2);
            controller_wait(2);
        }
        if (a->render & 0x10) {
            player_set_horizontal_velocity((byte *)a, 0x39999);
        } else {
            player_set_horizontal_velocity((byte *)a, -0x39999);
        }
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
        fighter_land_hard();
    }
    action_exit(a);
}

/* Both builds store these four words through incoming s4, with
 * controller-relative offsets. The caller must supply writable storage. */
void throw_store_pair_words(int first, int second, int third, int fourth)
{
    register int *incoming __asm__("$20");
    int *slots;
    __asm__("" : "=r"(incoming));
    slots = incoming + 0x690 / sizeof(int);
    controller_remove_masked(0, 0x8000);
    slots[0] = first;
    slots[3] = second;
    slots[2] = third;
    slots[1] = fourth;
}

/* Both ports compare the signed low half of incoming v1 with 160.
 * Keep the actor load before the shift into v0. */
void throw_airborne_pair_partner(void)
{
    Actor *a = g_current_controller->actor;
    register int incoming __asm__("$3");
    register int side __asm__("$2");
    __asm__("" : "=r"(incoming) : "r"(a));
    side = (short)incoming;
    *(short *)&a->x = side < 160 ? 0x106 : 0x39;
    *(short *)&a->y = 0xEF;
    animation_select_stream(0, 0x16);
    g_current_controller->stream += 4;
    animation_advance((byte *)a);
    actor_face_opponent(a);
    a->acceleration_y = 0;
    a->velocity_y = 0xFFF4B852;
    do {
        controller_wait(1);
    } while (g_current_controller->floor_y < *(short *)&a->y);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(a, 0, a->velocity_y, 0xF0A3, 0xFFF, -1);
    fighter_place_on_floor();
    g_current_controller->floor_y = *(short *)&a->y;
    g_current_controller->actor->flags &= ~0x100;
    fighter_get_up_stub();
    fighter_land_vertical_jump();
    action_exit(a);
}

void reaction_held_stagger_a(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_air_low_launch, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
}

void reaction_held_stagger_b(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_air_low_launch, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
}

void reaction_held_stagger_by_kind(void)
{
    Actor *temp_v1;

    if (g_current_controller->opponent_actor->kind == 0x1B) {
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        gameplay_sfx_wrapper(0x14, 0, (int) sfx_pan_from_view());
    }
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    hit_spawn_blood();
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_air_low_launch, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
}

void reaction_held_stagger(void)
{
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    animation_select_stream(0U, 0x1C);
    g_current_controller->args[6] = (u32) g_current_controller->stream;
    g_current_controller->stream += 0xC;
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(3);
    g_current_controller->stream = (byte *) g_current_controller->args[6];
    animation_play_phase(4U);
    action_exit(g_current_controller->actor);
}

void reaction_return_at_once(void) {}

void reaction_hold_get_up_pose(void)
{
    reaction_preamble(0, 0, 1, 0);
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(0, 0x1E);
    animation_play_phase(1);
    animation_play_phase(1);
    for (;;)
        controller_wait(0x100);
}

void reaction_wait_for_attacker(void) {
    reaction_preamble(0, 0, 1, 0);
    for (;;) controller_wait(1);
}

void reaction_pulled_over_attacker(void)
{
    camera_shake_one_tick();
    sfx_play_random_kind_sound(0x13, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->action = 0x61E;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, -0x32666, -0x7851E, 0x5A3D, 4, 0x2E);
    g_current_controller->action = 0;
    fighter_land_knockdown();
}

void reaction_held_push(void)
{
    int ticks;

    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->action = 0x61D;
    animation_select_second_phase(0x20);
    ticks = 0;
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x30000);
    animation_rate_init(3U);
    do {
        ticks += 1;
        animation_rate_advance();
        controller_wait(1);
    } while (ticks < 0x14);
    g_current_controller->action = 0;
    actor_clear_motion(g_current_controller->actor);
    /* No reload here. Stock actor_clear_motion and its callee 8002B1EC
     * preserve a0. This linker alias records that specific call sequence. */
    call_800328FC_live_a0();
}

void reaction_lifted_and_shaken(void)
{
    Actor *actor = g_current_controller->actor;
    int y = find_floor_by_span(0x30, actor->x >> 8, actor->y >> 8);
    int n, i, v;
    y = TARGET_AT(u32, scene_floors, (u32)y * sizeof(FloorSearchRow) + 4) << 8;
    n = 0;
    sfx_play_kind_sound(9, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, 0, 1, 0);
    g_current_controller->action = 0x61E;
    animation_select_stream(0, 0x31);
    animation_rate_init(2);
    y -= 0xD200;
    actor->velocity_y = -0x70000;
    actor->acceleration_y = 0x1800;
    g_current_controller->airborne_ticks = 1;
    do {
        n++;
        animation_rate_advance();
        controller_wait(1);
    } while (actor->y > y);
    actor_clear_motion(actor);
    v = 0x2000;
    for (i = 0; i < 0x3A - n; i++) {
        if (!(i & 7))
            v = -v;
        actor->velocity_y = v;
        animation_rate_advance();
        controller_wait(1);
    }
    g_current_controller->airborne_ticks = 0;
    g_current_controller->action = 0;
    fighter_fall_and_recover();
}

void reaction_follow_attacker_x(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *other = g_current_controller->opponent;
    int y = find_floor_by_span(0x30, actor->x >> 8, actor->y >> 8);
    y = TARGET_AT(u32, scene_floors, (u32)y * sizeof(FloorSearchRow) + 4) << 8;
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    camera_shake_one_tick();
    sfx_play_random_kind_sound(13, 3, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, 0, 0, 0);
    actor->y = y;
    animation_select_stream(0, 0x20);
    animation_seek_before_terminator();
    animation_advance((byte *)actor);
    controller_wait(1);
    do {
        g_current_controller->actor->x = other->actor->x;
        controller_wait(1);
    } while (g_current_controller->opponent->action == 0x11A);
    action_exit(actor);
}

void fighter_wait_forever(void) {
    for (;;) controller_wait(0x100);
}

void throw_run_by_kind(void)
{
    special_lock = 1;
    RESUME(field_800A1540[g_current_controller->actor->kind]);
}

void throw_player(void)
{
    Actor *temp_a0;
    Actor *temp_a0_2;
    Actor *temp_s1;
    Actor *temp_s2;
    Actor *temp_v1;
    Controller *controller;

    temp_s1 = g_current_controller->actor;
    award_scaled_experience(throw_victim, 0xC);
    controller = g_current_controller;
    temp_s2 = controller->actor;
    temp_a0 = throw_victim->actor;
    g_current_controller = throw_victim;
    throw_victim->actor = temp_a0;
    monk_drop_weapon(temp_a0);
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller = controller;
    controller->actor = temp_s2;
    throw_prepare_ground_pair(temp_s1);
    temp_v1 = throw_victim->actor;
    temp_v1->flags |= 0x8000;
    animation_play_throw_start(3U);
    controller_wait(3);
    animation_step_pair();
    controller_wait(8);
    temp_a0_2 = throw_victim->actor;
    temp_a0_2->flags &= 0xFFFF7FFF;
    actor_prioritize_current_draw();
    animation_step_pair();
    controller_wait(4);
    animation_step_pair();
    controller_wait(4);
    animation_step_pair();
    controller_wait(4);
    animation_step_pair();
    throw_release_partner(throw_victim_slide_out);
    controller_wait(2);
    animation_advance((byte *) temp_s1);
    controller_wait(4);
    animation_advance((byte *) temp_s1);
    controller_wait(0x1E);
    animation_play_phase(4U);
    actor_flip_facing((byte *) temp_s1);
    action_exit(temp_s1);
}

void throw_wait_for_action_change(void)
{
    g_current_controller->action = ACTION_HELD;
    do {
        controller_wait(1);
    } while (g_current_controller->args[7] == g_current_controller->opponent->action);
    g_current_controller->actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : g_current_controller->actor->y;
    action_exit(g_current_controller->actor);
}

void throw_prepare_ground_pair(Actor *a)
{
    Controller *saved, *c;
    action_begin(a);
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    sfx_play_kind_sound(11, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    separation_pause = 0x300;
    if (throw_victim != g_player_controller)
        g_current_controller->args[7] = (u32)throw_resolve_target_stream(0, 0x26);
    else
        g_current_controller->args[7] = (u32)throw_resolve_target_stream(1, field_800A15B8[a->kind]);
    g_current_controller->args[6] = (u32)throw_victim->actor;
    animation_select_stream(0, THROW_START_SLOT);
    actor_remove_attachments();
    saved = g_current_controller;
    c = throw_victim;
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
    special_lock = 1;
    throw_hold_partner(ACTION_HELD);
}
