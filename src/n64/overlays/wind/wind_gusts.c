#include "stage_sound.h"
#include "action_calls.h"
#include "wind_facing.h"
extern short separation_pause;
extern u16 strike_was_blocked;
extern int random_uniform(int);
extern void fighter_show_in_front(void), actor_prioritize_current_draw(void), animation_skip_phase(void), animation_seek_before_terminator(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void wind_boss_place_held_player(int, int), wind_boss_advance_held_player(int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern int strike_test_contact_by_index(Actor *, int);
extern void wind_boss_first_throw_reaction(void), wind_boss_second_throw_reaction(void), wind_player_held_by_boss(void);

/* Wind overlay functions (Task 8B W5). Names are analysis labels. */

/* Ternary magnitude test, as in the Task 7 PLAYER_WITHIN idiom. */
#define WITHIN(v, n) ((v) >= 0 ? (v) < (n) : -(v) < (n))

/* ---- wind_run_gusts ---- */
extern void scene_advance_frame(int, int), scene_advance_from_source(int, int), scene_reverse_from_source(int, int);
extern signed char sfx_pan_at_world_x(int);

/* 0x48-byte records addressed through scene_objects. */
typedef struct {
    byte pad0[0xC];
    int origin_x, origin_y, origin_z;
    byte pad18[0x14];
    int x, y, z;
    byte pad38[0xC];
    int frame_index;
} Record48;
/* Pairs of shorts; lists end with id -1. */
typedef struct {
    short id, arg;
} Pair;
extern Record48 *scene_objects;
/* 0xB8-byte records addressed through scene_floors. */
typedef struct {
    int x, y, z;
    byte padC[0xAC];
} RecordB8;
extern RecordB8 *scene_floors;
extern int gust_strength, gust_active, gust_ticks;
extern int field_802F60A4, field_802F60A8;
extern byte field_802F69A8[], field_802F69C8[];
extern Pair field_802F5CF4[], field_802F5D38[], field_802F5E1C[], field_802F5E58[];

#define REC(p) scene_objects[(p).id]
/* Copies the position words (+2C/+30/+34) of 0x48-byte record src into the
 * first three words of 0xB8-byte record dst. */
#define SYNC(dst, src)                                            \
    scene_floors[dst].x = scene_objects[src].x;     \
    scene_floors[dst].y = scene_objects[src].y;     \
    scene_floors[dst].z = scene_objects[src].z

/* Observed: marks the records named by four id/arg lists (threshold = 1, 0x1E
 * or 0x2E, copies +2C/+30/+34 into +C/+10/+14), then loops every two frames.
 * While gust_strength is 0 it occasionally (random_uniform) sets it to a
 * random signed multiple of 0x1000 and gust_ticks to 0x14A. Above 0x600 it
 * calls scene_advance_from_source on the field_802F5CF4 entries, below -0x600
 * scene_reverse_from_source, stopping at the first record past the threshold, and plays
 * sfx_play_tagged cues by the last record's state. It sets gust_active while
 * |gust_strength| > 0x4000 and decays gust_strength by 0x400 steps. The
 * other lists are stepped with scene_advance_from_source/scene_advance_frame, and seven
 * positions are copied from 0x48-byte records into 0xB8-byte records.
 * Hypothesis only: gust_strength behaves like a wind strength. */
void wind_run_gusts(void)
{
    int sfx_timer, count, playing;
    int i, k, lim, frames;

    sfx_timer = 0;
    count = 0;
    playing = 0;
    for (i = 0; field_802F5CF4[i].id != -1; i++) {
        REC(field_802F5CF4[i]).frame_index = 1;
        REC(field_802F5CF4[i]).origin_x = REC(field_802F5CF4[i]).x;
        REC(field_802F5CF4[i]).origin_y = REC(field_802F5CF4[i]).y;
        REC(field_802F5CF4[i]).origin_z = REC(field_802F5CF4[i]).z;
    }
    for (i = 0; field_802F5D38[i].id != -1; i++) {
        REC(field_802F5D38[i]).frame_index = 1;
        REC(field_802F5D38[i]).origin_x = REC(field_802F5D38[i]).x;
        REC(field_802F5D38[i]).origin_y = REC(field_802F5D38[i]).y;
        REC(field_802F5D38[i]).origin_z = REC(field_802F5D38[i]).z;
    }
    for (i = 0; field_802F5E1C[i].id != -1; i++) {
        REC(field_802F5E1C[i]).origin_x = REC(field_802F5E1C[i]).x;
        REC(field_802F5E1C[i]).origin_y = REC(field_802F5E1C[i]).y;
        REC(field_802F5E1C[i]).origin_z = REC(field_802F5E1C[i]).z;
    }
    REC(field_802F5E1C[0]).frame_index = REC(field_802F5E1C[7]).frame_index = 1;
    REC(field_802F5E1C[1]).frame_index = 1;
    REC(field_802F5E1C[8]).frame_index = 0x2E;
    REC(field_802F5E1C[2]).frame_index = 1;
    REC(field_802F5E1C[9]).frame_index = 1;
    REC(field_802F5E1C[3]).frame_index = REC(field_802F5E1C[10]).frame_index = 1;
    REC(field_802F5E1C[4]).frame_index = 0x2E;
    REC(field_802F5E1C[11]).frame_index = 0x2E;
    REC(field_802F5E1C[5]).frame_index = REC(field_802F5E1C[12]).frame_index = 1;
    REC(field_802F5E1C[6]).frame_index = 0x2E;
    REC(field_802F5E1C[13]).frame_index = 0x2E;
    for (i = 0; field_802F5E58[i].id != -1; i++) {
        REC(field_802F5E58[i]).frame_index = 1;
        REC(field_802F5E58[i]).origin_x = REC(field_802F5E58[i]).x;
        REC(field_802F5E58[i]).origin_y = REC(field_802F5E58[i]).y;
        REC(field_802F5E58[i]).origin_z = scene_objects[field_802F5E58[i].arg].z;
    }
    REC(field_802F5E58[5]).frame_index = 0x1E;
    REC(field_802F5E58[6]).frame_index = 0x1E;
    REC(field_802F5E58[7]).frame_index = 0x1E;
    REC(field_802F5E58[8]).frame_index = 0x1E;
    REC(field_802F5E58[9]).frame_index = 0x1E;
    REC(field_802F5E58[15]).frame_index = 0x1E;
    REC(field_802F5E58[16]).frame_index = 0x1E;
    REC(field_802F5E58[17]).frame_index = 0x1E;
    REC(field_802F5E58[18]).frame_index = 0x1E;
    REC(field_802F5E58[19]).frame_index = 0x1E;
    REC(field_802F5E58[25]).frame_index = 0x1E;
    REC(field_802F5E58[26]).frame_index = 0x1E;
    REC(field_802F5E58[27]).frame_index = 0x1E;
    REC(field_802F5E58[28]).frame_index = 0x1E;
    REC(field_802F5E58[29]).frame_index = 0x1E;
    REC(field_802F5E58[35]).frame_index = 0x1E;
    REC(field_802F5E58[36]).frame_index = 0x1E;
    REC(field_802F5E58[37]).frame_index = 0x1E;
    REC(field_802F5E58[38]).frame_index = 0x1E;
    REC(field_802F5E58[39]).frame_index = 0x1E;
    for (;;) {
        if (gust_strength == 0) {
            if (playing != 0 && field_802F60A4 == 0) {
                sfx_stop_descriptor(0x57);
                playing = 0;
            }
            if (gust_ticks-- < 0 && (u32)random_uniform(0x400) > 0x145) {
                if ((u32)random_uniform(0xA) > 5) {
                    gust_strength = random_uniform(0x30) << 12;
                    gust_ticks = 0x14A;
                } else {
                    gust_strength = -random_uniform(0x30) << 12;
                    gust_ticks = 0x14A;
                }
                if ((gust_strength < 0 ? -gust_strength : gust_strength) > 0x20)
                    sfx_play_tagged(0x6C, 0xC, 0, field_802F69A8);
            }
        }
        if (gust_strength > 0x600) {
            lim = 0x14;
            for (i = 0; field_802F5CF4[i].id != -1; i++) {
                if (REC(field_802F5CF4[i]).frame_index >= lim)
                    break;
                scene_advance_from_source(field_802F5CF4[i].id, field_802F5CF4[i].arg);
            }
            k = i - 1;
            if (REC(field_802F5CF4[k]).frame_index == 4)
                sfx_play_tagged(0x59, 0xE, 0, field_802F69C8);
            if (REC(field_802F5CF4[k]).frame_index == 0xC)
                sfx_play_tagged(0x5D, 0xE, 0, field_802F69C8);
        } else if (gust_strength < -0x600) {
            lim = 1;
            for (i = 0; field_802F5CF4[i].id != -1; i++) {
                if (REC(field_802F5CF4[i]).frame_index <= lim)
                    break;
                scene_reverse_from_source(field_802F5CF4[i].id, field_802F5CF4[i].arg);
            }
            k = i - 1;
            if (REC(field_802F5CF4[k]).frame_index == 0x13)
                sfx_play_tagged(0x5C, 0xE, 0, field_802F69C8);
            if (REC(field_802F5CF4[k]).frame_index == 0xB)
                sfx_play_tagged(0x5B, 0xE, 0, field_802F69C8);
            if (REC(field_802F5CF4[k]).frame_index == 5)
                sfx_play_tagged(0x5C, 0xE, 0, field_802F69C8);
            if (REC(field_802F5CF4[k]).frame_index == 2)
                sfx_play_tagged(0x54, 0xE, 0, field_802F69C8);
        }
        if ((gust_strength < 0 ? -gust_strength : gust_strength) > 0x4000 && gust_ticks > 0) {
            if (sfx_timer-- < 0 && gust_ticks > 0x3C) {
                sfx_play_tagged(random_uniform(3) + 0x4E, 0xC, 0, field_802F69A8);
                sfx_timer = 0x43;
            }
            gust_active = 1;
        } else {
            gust_active = 0;
        }
        if (gust_ticks-- < 0 && gust_strength != 0) {
            if (gust_strength > 0x400)
                gust_strength -= 0x400;
            else if (gust_strength < -0x400)
                gust_strength += 0x400;
            else {
                gust_strength = 0;
                gust_ticks = 0x3C;
            }
        }
        for (i = 0; field_802F5E58[i].id != -1; i++) {
            if (field_802F5E58[i].id == field_802F5E58[i].arg)
                scene_advance_frame(field_802F5E58[i].arg, field_802F5E58[i].arg);
            else
                scene_advance_from_source(field_802F5E58[i].id, field_802F5E58[i].arg);
            if (REC(field_802F5E58[i]).frame_index == 5 && i % 5 == 0 && field_802F60A8 != 0)
                gameplay_sfx_wrapper(0x73, 0, sfx_pan_at_world_x(REC(field_802F5E58[i]).x));
        }
        i = 0;
        if (playing == 0 && field_802F60A4 != 0) {
            gameplay_sfx_wrapper(0x57, 0, 0x40);
            playing = 1;
        }
        if (++count > 8 && field_802F60A4 != 0) {
            gameplay_sfx_wrapper(0x55, 0, 0x40);
            count = 0;
        }
        for (; field_802F5D38[i].id != -1; i++)
            scene_advance_from_source(field_802F5D38[i].id, field_802F5D38[i].arg);
        if (frames++ & 1)
            for (i = 0; field_802F5E1C[i].id != -1; i++)
                scene_advance_from_source(field_802F5E1C[i].id, field_802F5E1C[i].arg);
        SYNC(37, 613);
        SYNC(38, 614);
        SYNC(39, 615);
        SYNC(62, 860);
        SYNC(63, 873);
        SYNC(64, 886);
        SYNC(65, 899);
        controller_wait(2);
    }
}

/* Observed: steers the actor toward a point 0x3C00 to the side of the player
 * and 0x1E00 above it, two frames per animation step, until both velocity
 * terms are within 0x4000 or strike_test_contact_by_index returns 0x8000. Unless the result
 * was 0x4000 (or strike_was_blocked == 1) it then drives a scripted sequence on
 * both controllers, picks one of two branches with random_uniform(1000) < 500,
 * and finally descends until y reaches the second argument - 0x1000.
 * a0 is never read; a1 is the floor bound. */
void wind_boss_grab_and_throw(int unused, int floor)
{
    Actor *a = g_current_controller->actor;
    Controller *self = g_current_controller;
    int n, vx, vy, state, target_x, target_y, i;

    wind_boss_face_player(a);
    animation_select_stream(1, 1);
    state = 0x4000;
    actor_prioritize_current_draw();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    if (a->x < g_player_controller->actor->x)
        target_x = g_player_controller->actor->x - 0x3C00;
    else
        target_x = g_player_controller->actor->x + 0x3C00;
    target_y = g_player_controller->actor->y - 0x1E00;
    do {
        animation_advance((byte *)a);
        n = 0;
        do {
            if (state == 0x8000)
                goto done;
            state = strike_test_contact_by_index(g_current_controller->actor, 0xB) & 0xFFFF;
            if (state == 0x8000)
                goto done;
            vx = (target_x - a->x) << 4;
            player_set_horizontal_velocity((byte *)a, vx);
            n++;
            vy = (target_y - a->y) << 5;
            a->velocity_y = vy;
            controller_wait(1);
        } while (n < 2);
    } while (!WITHIN(vx, 0x4001) || !WITHIN(vy, 0x4001));
done:
    actor_clear_motion(a);
    if (state == 0x4000 || strike_was_blocked == 1)
        return;
    a->y -= 0x5A00;
    g_player_controller->opponent = g_current_controller;
    g_player_controller->airborne_ticks = 1;
    actor_install_reaction((int)wind_player_held_by_boss, g_player_controller);
    g_current_controller = g_player_controller;
    animation_select_stream(0, 0x20);
    i = 0;
    animation_seek_before_terminator();
    animation_advance((byte *)g_player_controller->actor);
    actor_clear_motion(g_player_controller->actor);
    g_current_controller = self;
    g_current_controller = g_player_controller;
    actor_face_opponent(g_player_controller->actor);
    g_current_controller = self;
    separation_pause = 0x3000;
    animation_select_stream(1, 8);
    sfx_play_random_sound(0x95, 3, 0, sfx_pan_from_view());
    wind_boss_place_held_player(0xA, 0x64);
    animation_advance((byte *)a);
    controller_wait(4);
    wind_boss_place_held_player(-0xF, 0x55);
    animation_advance((byte *)a);
    controller_wait(4);
    wind_boss_place_held_player(-0x1E, 0x4B);
    animation_advance((byte *)a);
    controller_wait(4);
    g_current_controller->airborne_ticks = 0;
    g_player_controller->airborne_ticks = 0;
    a->velocity_y = 0xFFEF0000;
    a->acceleration_y = 0x5000;
    g_player_controller->actor->velocity_y = 0xFFEF0000;
    g_player_controller->actor->acceleration_y = 0x5000;
    do {
        animation_advance((byte *)a);
        n = 0;
        do {
            controller_wait(1);
            n++;
        } while (n < 4);
        i++;
    } while (i < 7);
    g_current_controller->airborne_ticks = 1;
    g_player_controller->airborne_ticks = 1;
    a->acceleration_y = 1;
    g_player_controller->actor->acceleration_y = 1;
    if ((u32)random_uniform(1000) < 500) {
        sfx_play_random_sound(0x9A, 2, 0, sfx_pan_from_view());
        animation_select_stream(1, 0xA);
        g_current_controller = g_player_controller;
        animation_select_stream(1, 0x16);
        g_current_controller = self;
        fighter_show_in_front();
        animation_advance((byte *)a);
        wind_boss_advance_held_player(0x1E, 0x50);
        controller_wait(8);
        animation_advance((byte *)a);
        wind_boss_place_held_player(0x32, 0);
        controller_wait(8);
        animation_advance((byte *)a);
        wind_boss_place_held_player(0x46, -0x3C);
        controller_wait(8);
        animation_advance((byte *)a);
        wind_boss_place_held_player(0x41, -0x46);
        controller_wait(0x1E);
        animation_select_second_phase(0x4B);
        animation_advance((byte *)a);
        controller_wait(3);
        animation_advance((byte *)a);
        controller_wait(3);
        animation_advance((byte *)a);
        actor_install_reaction((int)wind_boss_first_throw_reaction, g_player_controller);
        controller_wait(3);
        animation_select_second_phase(0x4B);
        animation_skip_phase();
        animation_play_phase(3);
    } else {
        sfx_play_random_sound(0x98, 2, 0, sfx_pan_from_view());
        animation_select_stream(1, 9);
        g_current_controller = g_player_controller;
        animation_select_stream(1, 0x16);
        g_current_controller = self;
        animation_advance((byte *)a);
        g_player_controller->actor->render ^= 0x10;
        wind_boss_advance_held_player(-0x4B, 0x28);
        controller_wait(5);
        animation_advance((byte *)a);
        wind_boss_advance_held_player(-0x5A, -0x1E);
        controller_wait(5);
        animation_advance((byte *)a);
        wind_boss_advance_held_player(-0x14, -0x64);
        controller_wait(5);
        animation_advance((byte *)a);
        wind_boss_advance_held_player(0x64, -0x2D);
        controller_wait(5);
        animation_advance((byte *)a);
        wind_boss_advance_held_player(0x78, 0);
        controller_wait(5);
        actor_install_reaction((int)wind_boss_second_throw_reaction, g_player_controller);
    }
    separation_pause = 0;
    controller_wait(0x28);
    animation_select_stream(1, 4);
    a->velocity_y = 0x70000;
    do {
        animation_advance((byte *)a);
        controller_wait(3);
    } while (a->y < floor - 0x1000);
    animation_select_stream(1, 0);
}

