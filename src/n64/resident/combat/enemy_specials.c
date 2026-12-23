/* Special attacks shared by several enemy kinds. */
#include "action_calls.h"
#include "paired_animation.h"
#include "effect_spawn.h"
#include "stage_sound.h"
#include "actors.h"
#include "restart.h"

extern void animation_skip_phase(void);
extern void animation_step_secondary_at_word(u16 words, short index);
extern void actor_prioritize_current_draw(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void texture_release(int);
extern int actor_left_view(Actor *, int);
extern int strike_test_contact_by_index(Actor *, int);
extern u16 strike_was_blocked;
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
extern int strike_query(int, int);
/* Per-character word tables (indexed by actor kind). */
extern int *strike_lists_by_kind[];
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
extern void action_begin(Actor *);
extern void fighter_show_in_front(void);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16);
extern Controller *controller_clone_alloc(int, Process);
extern void controller_wait(int);
extern int animation_advance(byte *);
extern void animation_rate_init(u16);
extern void animation_rate_advance(void);
extern void enemy_spear_process(void);
extern void enemy_select_band(void);
extern void enemy_rising_strike_process(void);
extern void enemy_poll_reactions(void);
extern void enemy_end_action(void);
extern int random_uniform(int);
extern void actor_face_opponent(Actor *actor);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern int actor_outside_padded_view(Actor *a);
extern void enemy_teleport_dive_contact(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void actor_clear_motion(Actor *);
extern void actor_set_velocity_toward_opponent(Controller *, Actor *, int);
extern void actor_wall_distances(Actor *a, int *left, int *right);
extern int fire_god_voice_is_playing(void);
extern void fire_god_launch_six_effects(void);

void fighter_leap_secondary_3(void)
{
    animation_select_stream(1U, 3);
    actor_run_airborne_motion(g_current_controller->actor, 0x50000, -0xB47AE, 0x7851, 4, -1);
    animation_play_phase(2U);
    animation_step_secondary_at_word(3U, 3);
    animation_skip_phase();
}

void enemy_launch_rising_strikes(void)
{
    animation_select_stream(1, 6);
    animation_play_phase(5);
    g_current_controller->arg0 = (int)g_current_controller;
    g_current_controller->arg1 = 0;
    controller_clone_alloc(0x800, enemy_rising_strike_process);
    animation_select_stream(1, 6);
    animation_skip_phase();
    animation_play_phase(4);
    animation_step_secondary_at_word(8, 6);
    controller_wait(0x1E);
    if ((int)g_current_controller->arg1 == 1) {
        g_current_controller->arg0 = (int)g_current_controller;
        g_current_controller->arg1 = 0;
        controller_clone_alloc(0x800, enemy_rising_strike_process);
        controller_wait(0x28);
        if ((int)g_current_controller->arg1 == 1) {
            g_current_controller->arg0 = (int)g_current_controller;
            controller_clone_alloc(0x800, enemy_rising_strike_process);
            controller_wait(0x3C);
        }
    } else {
        controller_wait(0xF);
    }
}

void enemy_reappear_near_player(void)
{
    int dist = random_uniform(300) + 100;
    int i;
    actor_face_opponent(g_current_controller->actor);
    dist <<= 8;
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x = g_player_controller->actor->x + dist;
    else
        g_current_controller->actor->x = g_player_controller->actor->x - dist;
    if (g_current_controller->actor->x < 0x5D00)
        g_current_controller->actor->x += 0x32000;
    if (g_current_controller->actor->x > 0x333CB)
        g_current_controller->actor->x -= 0x32000;
    animation_select_stream(1, 13);
    gameplay_sfx_wrapper(0xF7, 0, sfx_pan_from_view());
    for (i = 0; i < 16; i++) {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
        if (i >= 6)
            enemy_poll_reactions();
    }
    enemy_end_action();
}

void enemy_teleport_beside_player(void)
{
    int left, right;
    Actor *a;
    int i;
    a = g_current_controller->actor;
    action_begin(a);
    g_current_controller->actor->velocity_x = 0;
    g_current_controller->actor->velocity_y = 0xFFF80000;
    g_current_controller->actor->acceleration_y = 0xFFFF0000;
    g_current_controller->field694 = a->y;
    gameplay_sfx_wrapper(0x152, 0, sfx_pan_from_view());
    if (!fire_god_voice_is_playing())
        sfx_play_random_sound(0x164, 5, 0, sfx_pan_from_view());
    controller_clone_alloc(0x100, fire_god_launch_six_effects);
    for (i = 0; i < 4; i++) {
        animation_select_stream(1, 11);
        animation_play_phase(6);
    }
    controller_wait(0x28);
    actor_clear_motion(a);
    a->y = g_current_controller->field694;
    actor_wall_distances(g_player_controller->actor, &left, &right);
    { Actor *pa = g_player_controller->actor;
    if (a->x < pa->x) {
        if (right < 0x1F5) a->x = pa->x - 0xAA00; else a->x = pa->x + 0xAA00;
    } else {
        if (left >= 0x1F5) a->x = pa->x - 0xAA00; else a->x = pa->x + 0xAA00;
    }
    }
    actor_face_opponent(a);
    animation_select_stream(0, 0x21);
    animation_play_phase(1);
}

void enemy_teleport_dive_tick(void)
{
    Actor *a = g_current_controller->actor;
    if (actor_outside_padded_view(a)) {
        *(int *)((byte *)a + 0x2C) += (a->x < g_player_controller->actor->x) ? 0x2BC00 : -0x2BC00;
        g_current_controller->field68C = (Controller *)enemy_teleport_dive_contact;
    }
}

/* Task 8B W3: hand reconstructions in global code 0x80040000-0x8004FFFF.
 * Names are analysis labels; field views come from actors.h. */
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

void enemy_throw_spear(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    int d;
    action_begin(a);
    g_current_controller->action = 0x1D;
    fighter_show_in_front();
    animation_select_stream(1, 2);
    animation_play_phase(3);
    c = controller_clone_alloc(0x800, enemy_spear_process);
    c->field680 = 0;
    c->field684 = g_current_controller;
    do {
        controller_wait(1);
    } while (c->field680 == 0);
    if (c->field680 == 2) {
        animation_advance((byte *)a);
        controller_wait(6);
        player_set_horizontal_velocity((byte *)c->actor, (c->actor->render & 0x10) ? 0x60000 : -0x60000);
        animation_rate_init(3);
        do {
            animation_rate_advance();
            controller_wait(1);
            d = g_player_controller->actor->x - a->x;
            if (d < 0) d = a->x - g_player_controller->actor->x;
        } while ((d >> 8) > 0x3C);
    }
    c->action = 0;
    g_current_controller->action = 0;
    if (c->field680 == 2) RESUME(enemy_select_band);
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

void grunt_2_leap(void)
{
    Actor *actor = g_current_controller->actor;
    int pass, i, result = 0x4000;
    action_begin(actor);
    pass = 0;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 0);
    actor->velocity_y = 0xFFFA0000;
    actor->acceleration_y = 0x6000;
    g_current_controller->airborne_ticks = 1;
    actor_set_velocity_toward_opponent(g_current_controller, actor, 0x26000);
    do {
        if (pass < 7) animation_advance((byte *)actor);
        i = 0;
        do {
            controller_wait(1);
            if (pass == 5 && result == 0x4000) {
                gameplay_sfx_wrapper(0x30, 0, sfx_pan_from_view());
                result = strike_test_contact_by_index(g_current_controller->actor, 0xE) & 0xFFFF;
            }
            if (pass == 6 && result == 0x4000)
                result = strike_test_contact_by_index(g_current_controller->actor, 0xF) & 0xFFFF;
            i++;
        } while (i < 2);
        pass++;
    } while (actor->y < g_current_controller->floor_y);
    actor->y = g_current_controller->floor_y;
    g_current_controller->airborne_ticks = 0;
    actor_clear_motion(actor);
    controller_wait(40);
    animation_select_second_phase(0x41);
    animation_play_phase(4);
}

void actor_step_with_partner(int dx, int dy)
{
    Controller *saved;
    Actor *partner;
    animation_advance((byte *)g_current_controller->actor);
    saved = g_current_controller;
    partner = saved->attachment;
    g_current_controller = partner->owner;
    animation_advance((byte *)partner);
    if (partner->render & 0x10)
        partner->x = saved->actor->x - dx;
    else
        partner->x = saved->actor->x + dx;
    partner->y = saved->actor->y + dy;
    g_current_controller = saved;
}
