/* Enemy ground strikes and ground projectiles. */
#include "effect_spawn.h"
#include "actors.h"
#include "action_calls.h"
#include "restart.h"

void actor_list_remove(Actor *a, Actor **head);
void controller_exit_current(void);
void controller_wait(int ticks);
byte *animation_select_stream(u16 bank, short index);
void animation_play_phase(u16 ticks);
extern int strike_query(int, int);
extern int animation_advance(byte *);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern byte *strike_lists_by_kind[];
extern void enemy_ground_projectile_partner(void);
extern void enemy_staged_projectile_impact(void);
extern void enemy_staged_projectile_flight(void);
extern void actor_step_with_partner(int, int);
extern int D_800C244C;
extern int D_802909E8;
extern int D_802909F0;
extern int D_802C0FF4;
extern int D_802E8224;
extern signed char field_800A0320;
extern int mirror_frame_ticks;
extern int field_800A1604;
extern int effect_spawn_x;
extern int effect_spawn_z;
extern int front_layer;
extern int effect_spawn_y;
extern int field_800A0FC0[];
extern int actor_left_view(Actor *a, int margin);
extern u16 strike_test_contact_by_index(Actor *a, u16 index);
extern void model_run_xz_quads(void);
extern void model_run_xy_quads(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern void texture_release(int id);
/* In the class-0x806 child the parent supplies eight words at +0x680.
 * Some of these offsets are pointer fields on other controllers. */
typedef struct {
    byte pad[0x680];
    u32 x, y, vx, vy, draw_offset_x, draw_offset_y, roll;
    int strike;
} Shot;
#define SHOT ((Shot *)g_current_controller)
#define ACTOR (g_current_controller->actor)
extern short separation_pause;
extern void actor_set_velocity_from_opponent(Controller *c, Actor *a, int v);
extern void throw_victim_get_up(void);
extern void throw_victim_slammed(void);
extern void fighter_land_and_exit(void);
extern void camera_shake_one_tick(void);

void enemy_leaping_slam(void)
{
    int hit, pass;
    Actor *actor = g_current_controller->actor;
    g_current_controller->action = 0x20F;
    action_begin(actor);
    animation_select_stream(0U, 4);
    animation_play_phase(3U);
    controller_wait(0xE);
    hit = 0x4000;
    sfx_play_panned(0x12, 0, (int) sfx_pan_from_view());
    animation_select_stream(1U, 6);
    animation_advance((byte *) actor);
    actor->velocity_y = -0x80000;
    actor->acceleration_y = -0x10000;
    g_current_controller->airborne_ticks = 1;
    g_current_controller->trait_flags |= 4;
    controller_wait(2);
    animation_advance((byte *) actor);
    controller_wait(4);
    animation_advance((byte *) actor);
    controller_wait(0x11);
    actor_clear_motion(actor);
    if (actor->x < g_player_controller->actor->x)
        actor->x = (u32)g_player_controller->actor->x - 1;
    else
        actor->x = (u32)g_player_controller->actor->x + 1;
    actor->velocity_y = 0x50000;
    actor->acceleration_y = 0xA000;
    separation_pause = 0x60;
    do {
        if (hit != 0x8000)
            hit = strike_test_contact_by_index(g_current_controller->actor, 0x13);
        if (hit == 0x8000) {
            if (actor->x < g_player_controller->actor->x)
                g_player_controller->actor->x = (u32)actor->x + 1;
            else
                g_player_controller->actor->x = (u32)actor->x - 1;
            if (g_player_controller->airborne_ticks == 1 || g_player_controller->actor->velocity_y ||
                g_player_controller->actor->y != g_player_controller->floor_y)
                g_player_controller->actor->y = actor->y;
        }
        controller_wait(1);
    } while (actor->y < g_current_controller->floor_y);
    g_current_controller->trait_flags &= 0xFFFB;
    actor_clear_motion(actor);
    actor->y = g_current_controller->floor_y;
    g_player_controller->actor->y = g_player_controller->floor_y;
    animation_select_second_phase(0x47);
    animation_play_phase(3U);
    actor_install_reaction((int) throw_victim_slammed, g_player_controller);
    camera_shake_one_tick();
    controller_wait(0xA);
    if (hit == 0x8000) {
        pass = 0;
        do {
            if (pass == 1) {
                actor_set_velocity_from_opponent(g_current_controller, actor, 0x60000);
            }
            animation_select_stream(1U, 6);
            animation_play_phase(3U);
            actor->velocity_y = -0xA0000;
            actor->acceleration_y = 0xC000;
            g_current_controller->airborne_ticks = 1;
            do {
                controller_wait(1);
            } while (actor->y < g_current_controller->floor_y);
            actor_clear_motion(actor);
            actor->y = g_current_controller->floor_y;
            if (pass == 1) {
                separation_pause = 0;
                actor_install_reaction((int) throw_victim_get_up, g_player_controller);
                RESUME(fighter_land_and_exit);
            }
            animation_select_second_phase(0x47);
            animation_play_phase(3U);
            sfx_play_panned(0x10, 0, (int) sfx_pan_from_view());
            camera_shake_one_tick();
            if (pass != 1) {
                actor_install_reaction((int)throw_victim_slammed, g_player_controller);
                controller_wait(10);
            } else {
                controller_wait(4);
            }
            pass++;
        } while (pass < 2);
        actor_clear_motion(actor);
        actor_install_reaction((int) throw_victim_get_up, g_player_controller);
    }
    separation_pause = 0;
}

void enemy_ground_strike_process(void)
{
    int texture;
    int i;

    spawn_effect_from_actor(g_current_controller->actor->kind, 0, 0x8C, 0, 0, &texture, 0x35E44);
    g_current_controller->actor->acceleration_y = 0x7851;
    gameplay_sfx_wrapper(0xF1, 0, sfx_pan_from_view());
    animation_select_stream(1, 3);
    animation_play_phase(3);
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(4);
        if ((strike_query(*(int *)(strike_lists_by_kind[g_current_controller->actor->kind] + 0x44), 0) & 0xFFFF) == 0x8000) {
            break;
        }
    }
    animation_play_phase(3);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void enemy_launch_ground_projectile(void)
{
    Actor *a = g_current_controller->actor;
    Controller *saved;
    Actor *partner;
    int i;
    action_begin(a);
    animation_select_stream(1, 10);
    animation_advance((byte *)a);
    controller_wait(6);
    animation_advance((byte *)a);
    controller_wait(6);
    animation_advance((byte *)a);
    saved = controller_clone_alloc(0x800, enemy_ground_projectile_partner);
    saved->field684 = 0;
    saved->field680 = (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    partner = saved->attachment;
    g_current_controller = partner->owner;
    animation_select_stream(1, 5);
    g_current_controller = saved;
    for (i = 0; i < 3; i++) {
        actor_step_with_partner(0x6E00, 0);
        controller_wait(2);
    }
    actor_step_with_partner(0x6E00, 0);
    controller_wait(2);
    if ((strike_query(*(int *)(strike_lists_by_kind[a->kind] + 0x38), 0) & 0xFFFF) != 0x8000) {
        actor_step_with_partner(0x6E00, 0);
        controller_wait(2);
        if ((strike_query(*(int *)(strike_lists_by_kind[a->kind] + 0x38), 0) & 0xFFFF) != 0x8000) {
            g_current_controller->attachment = 0;
            install_action(partner->owner, enemy_staged_projectile_flight);
            controller_wait(60);
            goto end;
        }
    }
    g_current_controller->attachment = 0;
    install_action(partner->owner, enemy_staged_projectile_impact);
    controller_wait(30);
end:
    animation_select_second_phase(0x4B);
    animation_play_phase(6);
}

void enemy_launch_raised_projectile(void)
{
    Actor *a = g_current_controller->actor;
    Controller *saved;
    Actor *partner;
    int i;
    action_begin(a);
    animation_select_stream(1, 9);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    saved = controller_clone_alloc(0x800, enemy_ground_projectile_partner);
    saved->field684 = (Controller *)1;
    saved->field680 = (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    partner = saved->attachment;
    g_current_controller = partner->owner;
    animation_select_stream(1, 5);
    g_current_controller = saved;
    for (i = 0; i < 3; i++) {
        actor_step_with_partner(0x2300, 0x2800);
        controller_wait(1);
    }
    actor_step_with_partner(0x2300, 0x2800);
    controller_wait(1);
    if ((strike_query(*(int *)(strike_lists_by_kind[a->kind] + 0x34), 0) & 0xFFFF) != 0x8000) {
        actor_step_with_partner(0x2300, 0x2800);
        controller_wait(1);
        if ((strike_query(*(int *)(strike_lists_by_kind[a->kind] + 0x34), 0) & 0xFFFF) != 0x8000) {
            g_current_controller->attachment = 0;
            install_action(partner->owner, enemy_staged_projectile_flight);
            controller_wait(50);
            goto end;
        }
    }
    g_current_controller->attachment = 0;
    install_action(partner->owner, enemy_staged_projectile_impact);
    controller_wait(20);
end:
    animation_select_second_phase(0x4A);
    animation_play_phase(6);
}

void grunt_shot_process(void)
{
    int texture;
    Actor *source = ACTOR;
    int kind = g_current_controller->args[0];
    int strike = SHOT->strike;
    int hit = 0x4000;
    int r, g, b, i;

    if (kind == 0x15)
        sfx_play_panned(0x126, 0, sfx_pan_from_view());
    if (kind == 0x17)
        sfx_play_panned(0x22B, 0, sfx_pan_from_view());
    else
        sfx_play_panned(0x22C, 0, sfx_pan_from_view());

    effect_spawn_x = g_current_controller->arg0;
    if (source->render & 0x10)
        effect_spawn_x = -effect_spawn_x;
    field_800A1604 = 0;
    mirror_frame_ticks = 2;
    D_802C0FF4 = 4;
    D_800C244C = -8;
    D_802909E8 = 0x80;
    D_802E8224 = 6;
    effect_spawn_z = ACTOR->z;
    g_current_controller->arg0 = ACTOR->x + ((u32)effect_spawn_x << 8);
    effect_spawn_y = (int)g_current_controller->arg1;
    g_current_controller->arg1 = (struct Pickup *)ACTOR->y;
    g_current_controller->args[0] = effect_spawn_z;

    if ((kind == 0x15) | (kind == 0x17)) {
        r = 0;
        g = 0x40;
        b = 0;
    } else if (kind == 0x16) {
        r = 0x40;
        g = 0x30;
        b = 0;
    } else {
        r = 0;
        g = 0;
        b = 0x40;
    }
    D_802909F0 = 0x18;
    g_current_controller->args[2] = r;
    g_current_controller->args[3] = g;
    g_current_controller->args[4] = b;
    controller_clone_alloc(0x15, model_run_xz_quads);
    controller_wait(1);
    D_802C0FF4 = 2;
    D_800C244C = -1;
    D_802909E8 = 0x80;
    D_802E8224 = 6;
    g_current_controller->arg0 = ACTOR->x + ((u32)effect_spawn_x << 8);
    g_current_controller->arg1 = (struct Pickup *)(ACTOR->y + ((u32)effect_spawn_y << 8));
    g_current_controller->args[0] = effect_spawn_z;
    g_current_controller->args[2] = r;
    g_current_controller->args[3] = g;
    g_current_controller->args[4] = b;
    controller_clone_alloc(0x15, model_run_xy_quads);

    spawn_effect_from_actor(kind, 6, 0x46, 90, 90, &texture, field_800A0FC0[kind]);
    ACTOR->y = ((ACTOR->y >> 8) + SHOT->y) << 8;
    ACTOR->draw_offset_y = SHOT->draw_offset_y;
    ACTOR->layer = front_layer;
    *(short *)&ACTOR->draw_priority = -1;
    if (g_current_controller->args[1] == 0x10) {
        ACTOR->velocity_x = -SHOT->vx;
        ACTOR->x = ((ACTOR->x >> 8) - SHOT->x) << 8;
        ACTOR->draw_offset_x = -SHOT->draw_offset_x;
        ACTOR->roll = -SHOT->roll;
    } else {
        ACTOR->velocity_x = SHOT->vx;
        ACTOR->x = ((ACTOR->x >> 8) + SHOT->x) << 8;
        ACTOR->draw_offset_x = SHOT->draw_offset_x;
        ACTOR->roll = SHOT->roll;
    }
    ACTOR->velocity_y = SHOT->vy;
    animation_select_stream(1, 6);
    do {
        animation_advance((byte *)ACTOR);
        for (i = 0; i < 2; i++) {
            if (hit == 0x4000)
                hit = strike_test_contact_by_index(ACTOR, strike);
            if (hit == 0x8000)
                goto impact;
            controller_wait(1);
        }
    } while (!*(byte *)&field_800A0320 && !actor_left_view(ACTOR, 200));
    goto release;

impact:
    if (kind == 0x16)
        sfx_stop_descriptor(0x127);
    if (kind == 0x18)
        sfx_play_panned(1, 0, sfx_pan_from_view());
    else
        sfx_play_panned(0x128, 0, sfx_pan_from_view());
    actor_clear_motion(ACTOR);
    animation_select_stream(1, 7);
    animation_play_phase(4);

release:
    texture_release(texture);
    actor_list_remove(ACTOR, &active_actors);
    controller_exit_current();
}
