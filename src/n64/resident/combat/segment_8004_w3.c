#include "effect_spawn.h"
#include "stage_sound.h"
/* Task 8B W3: hand reconstructions in global code 0x80040000-0x8004FFFF.
 * Names are analysis labels; field views come from actors.h. */
#include "action_calls.h"
extern void actor_prioritize_current_draw(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void texture_release(int);
extern int actor_left_view(Actor *, int);
extern int strike_test_contact_by_index(Actor *, int);
extern u16 strike_was_blocked;

extern short ice_direction;
extern int effect_spawn_x, effect_spawn_y, effect_spawn_z;
extern int mirror_frame_ticks, field_800A1604;
extern byte *player_package;
extern byte field_802C1B88[];
extern int strike_query(int, int);
extern void animation_play_primary(u16, short);
extern void actor_apply_local_displacement(byte *, int, int);
extern void model_launch_short_ice_quads(void), effect_create_mirrored_pair(void);
extern void special_ice_finish(void);
extern void special_ice_point_blank(int, int, int, int);
extern void special_ice_shot_flight(void), special_ice_impact_process(void);
extern void launch_staged_projectile(Process);
extern void action_begin_by_mode(int, int, int, Actor *);
extern void wess_stop_sequence(int);
extern int wess_tag_status(int);

/* Per-character word tables (indexed by actor kind). */
extern int *strike_lists_by_kind[];

/* Controller words 0x680-0x68B as written here (actors.h types 0x684 as a pointer). */
typedef struct {
    byte pad[0x680];
    int field680, field684, field688;
} ControllerWords680;

extern void actor_shake_twelve_ticks(void);
extern void player_set_horizontal_velocity(byte *, int);

/* crop_width = |actor x - (owner actor x + off)| >> 9; d keeps the distance. */
#define TRACK(owner, off, d)                                                \
    {                                                                       \
        int t = (owner)->actor->x + (off);                                  \
        Actor *a = g_current_controller->actor;                             \
        d = a->x - t;                                                       \
        if (d < 0)                                                          \
            d = t - a->x;                                                   \
        a->crop_width = d >> 9;                                               \
    }

#define TICK(test)                                                          \
    if (!(tick & 7))                                                        \
        sfx_play_random_sound(0x182, 3, 0, sfx_pan_from_view());                        \
    if (hit == 0x4000)                                                      \
        hit = strike_test_contact_by_index(g_current_controller->actor, test) & 0xFFFF;    \
    if (hit == 0x8000) {                                                    \
        if (strike_was_blocked == 1)                                            \
            goto bounce;                                                    \
        goto fall;                                                          \
    }

/* Observed: spawns an effect actor (spawn_effect_from_actor), sets horizontal velocity
 * by facing and plays sfx 0x13E, then each frame stores the scaled distance to
 * the owner's actor (Controller field684) in crop_width (clamped to 0xFD).  The
 * table word 0x16 (0x17 once the distance exceeds 0x1F400 or the owner action
 * is 0x610) of strike_lists_by_kind[kind] is tested with strike_query until it
 * leaves 0x4000; 0x8000 snaps next to the player and either calls
 * actor_shake_twelve_ticks or holds action 0x11A while the owner stays in action 0x1D.
 * Ends with field680 = 1 and resource release. */
void enemy_spear_process(void)
{
    int texture;
    Actor *self = g_current_controller->actor;
    Controller *owner = g_current_controller->field684;
    Actor *mover;
    int hit, sel, off, vel, d;

    spawn_effect_from_actor(self->kind, 3, self->body_height, 0xFE, 0x18, &texture, 0x3FA40);
    hit = 0x4000;
    actor_prioritize_current_draw();
    g_current_controller->actor->flags |= 0x40;
    mover = g_current_controller->actor;
    if (mover->render & 0x10) {
        off = -0x1400;
        vel = -0xA0000;
    } else {
        off = 0x1400;
        vel = 0xA0000;
    }
    sel = 0x16;
    player_set_horizontal_velocity((byte *)mover, vel);
    g_current_controller->actor->x += off;
    g_current_controller->actor->y += 0x3000;
    gameplay_sfx_wrapper(0x13E, 0, sfx_pan_from_view());
    animation_select_stream(1, 3);
    animation_rate_init(3);
    do {
        TRACK(owner, off, d);
        if (g_current_controller->actor->crop_width >= 0xFE)
            g_current_controller->actor->crop_width = 0xFD;
        animation_rate_advance();
        controller_wait(1);
        if (d > 0x1F400 || owner->action == 0x610)
            sel = 0x17;
        if (hit == 0x4000)
            hit = (u16)strike_query(strike_lists_by_kind[g_current_controller->actor->kind][sel], 0);
        if (hit == 0x8000)
            goto landed;
    } while (!actor_left_view(g_current_controller->actor, 0x2BC));
    goto done;
landed:
    actor_clear_motion(g_current_controller->actor);
    if ((strike_was_blocked == 1) | (sel == 0x17)) {
        if (g_current_controller->actor->render & 0x10)
            g_current_controller->actor->x = g_player_controller->actor->x + 0x1400;
        else
            g_current_controller->actor->x = g_player_controller->actor->x - 0x1400;
        TRACK(owner, off, d);
        if (g_current_controller->actor->crop_width >= 0xFE)
            g_current_controller->actor->crop_width = 0xFD;
        actor_shake_twelve_ticks();
    } else {
        if (g_current_controller->actor->render & 0x10)
            g_current_controller->actor->x = g_player_controller->actor->x - 0x1400;
        else
            g_current_controller->actor->x = g_player_controller->actor->x + 0x1400;
        TRACK(owner, off, d);
        if (g_current_controller->actor->crop_width >= 0xFE)
            g_current_controller->actor->crop_width = 0xFD;
        g_current_controller->action = 0x11A;
        animation_select_second_phase(0x44);
        animation_advance((byte *)g_current_controller->actor);
        sfx_play_random_sound(0x140, 2, 0, sfx_pan_from_view());
        actor_shake_twelve_ticks();
        g_current_controller->field680 = 2;
        do {
            TRACK(owner, off, d);
            if (g_current_controller->actor->crop_width < 0)
                g_current_controller->actor->crop_width = 0;
            if (g_current_controller->actor->crop_width >= 0xFE)
                g_current_controller->actor->crop_width = 0xFD;
            controller_wait(1);
        } while (g_current_controller->action == 0x11A && owner->action == 0x1D
                 && !(owner->control_flags & 4) && owner->health != 0);
        if (owner->action == 0x610 || (owner->control_flags & 4) || owner->health == 0)
            g_player_controller->airborne_ticks = 1;
        g_current_controller->action = 0;
    }
done:
    g_current_controller->field680 = 1;
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_wait(0x32);
    controller_exit_current();
}

/* Observed: spawns an effect actor (spawn_effect_from_actor, texture slot returned via
 * pointer), then runs five timed movement phases (7, 20, 20, 20 frames, then
 * until actor_left_view(actor, 0xA0) is non-zero) mirrored by args[1] == 0x10.
 * Every 8th frame plays cue 0x182; strike_test_contact_by_index is polled until it reports
 * something other than 0x4000, and 0x8000 ends the flight: strike_was_blocked == 1
 * gives a 40-frame bounce, otherwise cue 0x185 and a 40-frame fall.  The 0x8000
 * test sits in every loop (GCC cross-jumps them; the constant 1 is reloaded per
 * loop in the ROM). */
void enemy_looping_projectile_process(void)
{
    int texture;
    int i, tick, hit, dx, dphase;

    spawn_effect_from_actor(g_current_controller->actor->kind, 1, 0x46, 0x1E, 0x1E, &texture, 0x33EDC);
    actor_prioritize_current_draw();
    tick = 0;
    hit = 0x4000;
    if (g_current_controller->args[1] == 0x10) {
        g_current_controller->actor->x -= 0x5C00;
        dx = 0x7000;
        g_current_controller->actor->velocity_x = -0xA0000;
    } else {
        g_current_controller->actor->x += 0x5C00;
        dx = -0x7000;
        g_current_controller->actor->velocity_x = 0xA0000;
    }
    animation_select_stream(1, 1);
    i = 0;
    do {
        tick++;
        TICK(0x11);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->velocity_x += dx;
        controller_wait(1);
    } while (i < 7);
    dphase = 0x2000;
    i = 0;
    g_current_controller->actor->velocity_y = -0x30000;
    do {
        tick++;
        TICK(0x11);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->velocity_x += dx;
        g_current_controller->actor->velocity_y += dphase;
        controller_wait(1);
    } while (i < 0x14);
    if (g_current_controller->args[1] == 0x10) {
        dx = -0x4000;
        g_current_controller->actor->velocity_x = 0xA0000;
    } else {
        dx = 0x4000;
        g_current_controller->actor->velocity_x = -0xA0000;
    }
    dphase = -0x4000;
    i = 0;
    g_current_controller->actor->velocity_y = 0x40000;
    do {
        tick++;
        TICK(0x12);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->velocity_x += dx;
        g_current_controller->actor->velocity_y += dphase;
        controller_wait(1);
    } while (i < 0x14);
    dphase = 0x2000;
    i = 0;
    g_current_controller->actor->velocity_y = -0x30000;
    do {
        tick++;
        TICK(0x12);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->velocity_x += dx;
        g_current_controller->actor->velocity_y += dphase;
        controller_wait(1);
    } while (i < 0x14);
    if (g_current_controller->args[1] == 0x10) {
        dx = 0x4000;
        g_current_controller->actor->velocity_x = -0xA0000;
    } else {
        dx = -0x4000;
        g_current_controller->actor->velocity_x = 0xA0000;
    }
    g_current_controller->actor->velocity_y = 0x48000;
    dphase = -0x4000;
    i = 0;
    do {
        tick++;
        TICK(0x11);
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->velocity_x += dx;
        g_current_controller->actor->velocity_y += dphase;
        controller_wait(1);
    } while (i < 0x14);
    dx = -dx;
    do {
        tick++;
        TICK(0x11);
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->velocity_x += dx;
        controller_wait(1);
    } while (!actor_left_view(g_current_controller->actor, 0xA0));
    goto done;
bounce:
    animation_select_stream(1, 1);
    g_current_controller->actor->velocity_x = (int)g_current_controller->actor->velocity_x >> 2;
    g_current_controller->actor->velocity_x = -g_current_controller->actor->velocity_x;
    i = 0;
    g_current_controller->actor->velocity_y = -0x40000;
    do {
        i++;
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor->velocity_y += 0xA000;
        controller_wait(1);
    } while (i < 0x28);
    goto done;
fall:
    i = 0;
    sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    do {
        i++;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
    } while (i < 0x28);
done:
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

/* Observed: checks the 0x700 tag and action 0x1A, charges mana (0x60 or
 * 0x20 depending on ice_direction), then for the mode in ice_direction (0-2,
 * others reset to 0) sets offsets, spawns effect_create_mirrored_pair and model_launch_short_ice_quads
 * clones at the computed position, sets up the attachment actor, and runs a
 * fixed animation/wait sequence before special_ice_finish.  The 0x688 store must
 * follow the effect_spawn_z store for the ROM schedule; mode 1 picks the
 * launch_staged_projectile process by strike_query == 0x8000 with two calls (cross-jumped). */
void special_ice_blast(void)
{
    Actor *self = g_current_controller->actor;
    Actor *saved_actor;
    u32 saved_arg;
    byte *saved_stream;
    Controller *c;
    short dx, dy;
    u16 state;
    int y;

    if (controller_find_masked(0x700, 0xFFFF) != 0)
        action_exit(g_current_controller->actor);
    if (g_current_controller->action == 0x1A)
        action_exit(g_current_controller->actor);
    if (ice_direction == 2) {
        if (g_current_controller->mana < 0x60)
            action_exit(g_current_controller->actor);
        g_current_controller->mana -= 0x60;
    } else {
        if (g_current_controller->mana < 0x20)
            action_exit(g_current_controller->actor);
        g_current_controller->mana -= 0x20;
    }
    if (ice_direction == 2)
        action_begin_by_mode(1, 0x22, 0, self);
    else
        action_begin_by_mode(1, 0x1A, 0, self);
    special_lock = 1;
    switch (ice_direction) {
    case 1:
        animation_play_primary(3, 0x2C);
        effect_spawn_x = 0x5DC0;
        effect_spawn_y = 0x1388;
        break;
    case 2:
        animation_play_primary(3, 0x2D);
        effect_spawn_x = 0x6590;
        effect_spawn_y = 0x84D0;
        break;
    case 0:
        animation_play_primary(3, 0x24);
        effect_spawn_x = 0x7000;
        effect_spawn_y = 0x55F0;
        break;
    default:
        ice_direction = 0;
        animation_play_primary(3, 0x24);
        effect_spawn_x = 0x7000;
        effect_spawn_y = 0x55F0;
        break;
    }
    if (wess_tag_status(7) == 3)
        wess_stop_sequence(7);
    sfx_play_tagged(0, 7, sfx_pan_from_view(), field_802C1B88);
    saved_arg = g_current_controller->args[6];
    saved_stream = g_current_controller->stream;
    g_current_controller->stream = (byte *)0xF88;
    g_current_controller->args[6] = (u32)player_package;
    g_current_controller->args[7] = 6;
    field_800A1604 = 0;
    mirror_frame_ticks = 2;
    if (self->render & 0x10)
        effect_spawn_x = ((ControllerWords680 *)g_current_controller)->field680 = g_current_controller->actor->x - effect_spawn_x;
    else
        effect_spawn_x = ((ControllerWords680 *)g_current_controller)->field680 = g_current_controller->actor->x + effect_spawn_x;
    y = g_current_controller->actor->y + effect_spawn_y;
    ((ControllerWords680 *)g_current_controller)->field684 = y;
    effect_spawn_y = y;
    effect_spawn_z = g_current_controller->actor->z;
    ((ControllerWords680 *)g_current_controller)->field688 = 0xF0;
    controller_clone_alloc(0x100, effect_create_mirrored_pair);
    g_current_controller->stream = saved_stream;
    c = controller_clone_alloc(0x100, model_launch_short_ice_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)(effect_spawn_y - 0xD600);
    c->args[0] = effect_spawn_z;
    g_current_controller->args[6] = saved_arg;
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    switch (ice_direction) {
    case 0:
        dx = 0xD8;
        g_current_controller->attachment->roll = 0;
        g_current_controller->attachment->draw_offset_x = 0;
        g_current_controller->attachment->draw_offset_y = 0;
        dy = 0x54;
        break;
    case 1:
        g_current_controller->attachment->roll = -0x200;
        g_current_controller->attachment->draw_offset_x = -0x6C;
        g_current_controller->attachment->draw_offset_y = 0;
        dx = 0xB8;
        dy = 0x16;
        if (g_current_controller->actor->render & 0x10) {
            g_current_controller->attachment->roll = 0x200;
            g_current_controller->attachment->draw_offset_x = 0x6C;
        }
        break;
    case 2:
        g_current_controller->attachment->roll = 0x200;
        g_current_controller->attachment->draw_offset_x = -0x6C;
        g_current_controller->attachment->draw_offset_y = 0;
        dx = -0x7C;
        dy = 0;
        if (g_current_controller->actor->render & 0x10) {
            g_current_controller->attachment->roll = -0x200;
            g_current_controller->attachment->draw_offset_x = 0x6C;
        }
        break;
    }
    actor_apply_local_displacement((byte *)g_current_controller->attachment, dx, dy);
    if (ice_direction == 0) {
        special_ice_point_blank(7, 0x12, -0x48, 0x2D);
    } else {
        saved_actor = g_current_controller->actor;
        g_current_controller->actor = (Actor *)g_current_controller->args[6];
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor = saved_actor;
    }
    if (ice_direction == 1) {
        g_current_controller->actor->tag = 0x700;
        state = strike_query(strike_lists_by_kind[g_current_controller->actor->kind][0x6C / 4], 0);
        if (state == 0x8000)
            launch_staged_projectile(special_ice_impact_process);
        else
            launch_staged_projectile(special_ice_shot_flight);
        g_current_controller->actor->tag = 0;
    } else {
        launch_staged_projectile(special_ice_shot_flight);
    }
    animation_advance((byte *)g_current_controller->actor);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5);
    special_ice_finish();
}
