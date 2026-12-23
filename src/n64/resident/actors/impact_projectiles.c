#include "floor_search.h"
#include "stage_sound.h"
#include "action_calls.h"
#include "target_access.h"
#include "effect_spawn.h"
extern int *strike_lists_by_kind[];

extern int effect_spawn_x, effect_spawn_z, effect_spawn_y;
extern u16 strike_was_blocked;
extern u16 strike_query(int action, u16 mode);
extern int actor_left_view(Actor *a, int margin);
extern void model_launch_purple_quads(void), spawn_projectile_trail(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void player_set_horizontal_velocity(byte *data, u32 velocity);
extern void texture_release(int id);

extern void model_launch_green_quads(void);
extern void sfx_play_random_sound(int base, unsigned int count, int unused, int value);
extern void animation_skip_phase(void);
extern FloorSearchRow *scene_floors;

/* The class 0x100 process reads its inherited position at +6F4..+6FC.
 * Each call snapshots the shared coordinates after allocation. Keep
 * the first two attempts volatile and the last in the next call's
 * delay slot, even when the allocation returned zero. */

/* 80045A0C clears the owner's link and installs this entry on the
 * sleeping partner. The actor retains the texture ID across the restart. */
void run_detached_projectile(void)
{
    Controller *impact;
    int x, y, z;
    Actor *a = g_current_controller->actor;
    int contact;
    u32 acceleration;

    sfx_play_panned(0x1CC, 0, sfx_pan_from_view());
    if (g_current_controller->actor->render & 0x10) {
        a->velocity_x = -0x20000;
        acceleration = -0x5000;
    } else {
        a->velocity_x = 0x20000;
        acceleration = 0x5000;
    }
    animation_select_second_phase(0x46);
    animation_rate_init(2);
    do {
        player_set_horizontal_velocity((byte *)a, a->velocity_x + acceleration);
        contact = strike_query(strike_lists_by_kind[g_current_controller->actor->kind][19], 0);
        if (contact == 0x8000)
            break;
        animation_rate_advance();
        controller_wait(1);
    } while (!actor_left_view(g_current_controller->actor, 160));
    sfx_stop_descriptor(0x1CC);
    if (contact == 0x8000) {
        actor_clear_motion(g_current_controller->actor);
        if (g_current_controller->actor->render & 0x10)
            g_current_controller->actor->x = g_player_controller->actor->x + 0x1E00;
        else
            g_current_controller->actor->x = g_player_controller->actor->x - 0x1E00;
        g_current_controller->actor->y += 0x5000;
        sfx_play_random_sound(0x1C4, 4, 0, sfx_pan_from_view());
        effect_spawn_x = g_current_controller->actor->x;
        effect_spawn_y = g_current_controller->actor->y - 0xD000u;
        effect_spawn_z = g_current_controller->actor->z;
        impact = controller_clone_alloc(0x100, model_launch_green_quads);
        x = effect_spawn_x;
        y = effect_spawn_y;
        z = effect_spawn_z;
        TARGET_AT(int, impact, 0x6F4) = x;
        TARGET_AT(int, impact, 0x6F8) = y;
        TARGET_DELAY_SLOT_AT(int, impact, 0x6FC) = z;
        animation_select_second_phase(0x46);
        animation_skip_phase();
        animation_play_phase(3);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}

/* The first two tests use distinct selectors. Later ones reuse index
 * 22 until contact or the fortieth test. Only contact aligns player X. */
void run_player_alignment_strike(void)
{
    Controller *impact;
    int x, y, z;
    int texture, index, ticks;
    int contact;
    Actor *a;

    spawn_effect_from_actor(g_current_controller->actor->kind, 7, 108, 40, 120, &texture, 0x4EBD0);
    a = g_current_controller->actor;
    contact = 0x4000;
    if (a->render & 0x10)
        a->x -= 0xFA00;
    else
        a->x += 0xFA00;
    effect_spawn_x = g_current_controller->actor->x;
    effect_spawn_y = g_current_controller->actor->y - 0x4000;
    effect_spawn_z = g_current_controller->actor->z;
    impact = controller_clone_alloc(0x100, model_launch_green_quads);
    ticks = 0;
    x = effect_spawn_x;
    y = effect_spawn_y;
    z = effect_spawn_z;
    TARGET_AT(int, impact, 0x6F4) = x;
    TARGET_AT(int, impact, 0x6F8) = y;
    TARGET_DELAY_SLOT_AT(int, impact, 0x6FC) = z;
    sfx_play_panned(0x1C8, 0, sfx_pan_from_view());
    animation_select_stream(1, 7);
    do {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(3);
        index = ticks == 0 ? 20 : ticks != 1 ? 22 : 21;
        if (index)
            contact = strike_query(strike_lists_by_kind[g_current_controller->actor->kind][index], 0);
        ticks++;
        if (contact == 0x8000)
            break;
    } while (ticks < 40);
    if (contact == 0x8000) {
        g_player_controller->actor->x = g_current_controller->actor->x;
        animation_rate_init(3);
        ticks = 0;
        do {
            animation_rate_advance();
            controller_wait(1);
        } while (++ticks < 52);
    }
    animation_select_second_phase(0x48);
    animation_play_phase(3);
    sfx_stop_descriptor(0x1C8);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(texture);
    controller_exit_current();
}

/* The search can return -1. Stock still reads the record before the
 * table, unlike the projection helper in 80044964. Keep slot and Y in
 * one local for GCC. */
void run_descending_projectile(void)
{
    Controller *impact;
    int x, y, z;
    int texture;
    int floor;
    Actor *a;

    floor = find_floor_by_span(48, g_current_controller->actor->x >> 8,
                         g_current_controller->actor->y >> 8);
    floor = TARGET_AT(u32, scene_floors, (u32)floor * sizeof(FloorSearchRow) + 4) << 8;
    spawn_effect_from_actor(g_current_controller->actor->kind, 2, 126, 40, 40, &texture, 0x2E66C);
    a = g_current_controller->actor;
    if (a->render & 0x10) {
        a->x += 0x200;
        player_set_horizontal_velocity((byte *)g_current_controller->actor, -0x80000);
    } else {
        a->x -= 0x200;
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0x80000);
    }
    g_current_controller->actor->y += 0x200;
    g_current_controller->actor->velocity_y = 0x80000;
    animation_select_second_phase(0x43);
    animation_rate_init(3);
    while (strike_query(strike_lists_by_kind[g_current_controller->actor->kind][16], 0) != 0x8000) {
        animation_rate_advance();
        controller_wait(1);
        if (g_current_controller->actor->y >= (int)((u32)floor + 0xA000))
            break;
    }
    actor_clear_motion(g_current_controller->actor);
    effect_spawn_x = g_current_controller->actor->x;
    effect_spawn_y = g_current_controller->actor->y - 0xC000u;
    effect_spawn_z = g_current_controller->actor->z;
    impact = controller_clone_alloc(0x100, model_launch_purple_quads);
    x = effect_spawn_x;
    y = effect_spawn_y;
    z = effect_spawn_z;
    TARGET_AT(int, impact, 0x6F4) = x;
    TARGET_AT(int, impact, 0x6F8) = y;
    TARGET_DELAY_SLOT_AT(int, impact, 0x6FC) = z;
    sfx_play_panned(0x1CB, 0, sfx_pan_from_view());
    animation_select_stream(1, 6);
    g_current_controller->actor->y += 0x3C00;
    animation_play_phase(2);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(texture);
    controller_exit_current();
}

/* The last trail can inherit the just-removed actor. 8004817C reads
 * its payload before the selector can pop and clear the same slot. */
void run_trailing_projectile(void)
{
    int texture;
    Actor *a;
    Controller *impact;
    int contact, ticks, x, y, z;

    spawn_effect_from_actor(g_current_controller->actor->kind, 6, 126, 40, 40, &texture, 0x2E66C);
    g_current_controller->actor->y += 0x5400;
    animation_select_stream(1, 4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    a = g_current_controller->actor;
    player_set_horizontal_velocity((byte *)a, (a->render & 0x10) ? -0x90000 : 0x90000);
    ticks = 0;
    for (;;) {
        controller_wait(1);
        contact = strike_query(strike_lists_by_kind[g_current_controller->actor->kind][12], 0);
        if (contact == 0x8000)
            break;
        if (++ticks == 3) {
            controller_clone_alloc(0x800, spawn_projectile_trail);
            ticks = 0;
        }
        if (actor_left_view(g_current_controller->actor, 150))
            break;
    }
    if (contact == 0x8000) {
        actor_clear_motion(g_current_controller->actor);
        if (strike_was_blocked == 1)
            sfx_play_panned(0x1CA, 0, sfx_pan_from_view());
        else
            sfx_play_panned(0x1CB, 0, sfx_pan_from_view());
        if (g_current_controller->actor->render & 0x10)
            effect_spawn_x = g_player_controller->actor->x + 0x1400;
        else
            effect_spawn_x = g_player_controller->actor->x - 0x1400;
        effect_spawn_y = g_current_controller->actor->y - 0x10000u;
        effect_spawn_z = g_current_controller->actor->z;
        impact = controller_clone_alloc(0x100, model_launch_purple_quads);
        x = effect_spawn_x;
        y = effect_spawn_y;
        z = effect_spawn_z;
        TARGET_AT(int, impact, 0x6F4) = x;
        TARGET_AT(int, impact, 0x6F8) = y;
        TARGET_DELAY_SLOT_AT(int, impact, 0x6FC) = z;
        controller_clone_alloc(0x800, spawn_projectile_trail);
    }
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
