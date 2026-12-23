/* Reactions that stagger or push a fighter on the ground. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "actors.h"
#include "restart.h"

extern void reaction_preamble(int, int, int, int);
extern void monk_drop_weapon(Actor *);
extern void animation_play_primary(u16 ticks, short index);
extern void animation_start_primary(short index);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void camera_shake_one_tick(void);
extern int controller_opponent_side(Controller *);
extern void hit_blood_start(void);
/* Register view. The maintained callee consumes just the first word. */
extern void actor_push_from_opponent(int, int, int);
extern void sfx_play_hit_7_or_8(void);
extern void sfx_play_hit_5_or_6(void);
extern void reaction_run_launch(void);
extern void reaction_airborne_knockdown(void);
extern void reaction_sweep_fall(void);
extern void blood_start_for_victim(void);
int abs(int);
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern void reaction_light_hit_airborne(void);
extern void reaction_limit_streak_6_4(void);
extern void sfx_play_panned(int, int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern int stage_id;
extern int fighter_is_low(void);
extern void D_80052D54(void);
extern void D_80062010(void);
extern void grunt_drop_weapon(Actor *);
extern void reaction_push_attacker_from_corner(int);
extern void fighter_land_knockdown(void);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);

void reaction_stumble_at_39999(void)
{
    reaction_preamble(0, 0, 0, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_stumble_at_64ccc(void)
{
    reaction_preamble(0, 0, 0, 0);
    g_current_controller->arg0 = 0x64CCC;
    reaction_stumble();
}

void reaction_light_stagger(void)
{
    Actor *a = g_current_controller->actor;
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = a->x;
    g_current_controller->args[7] = a->y;
    g_current_controller->arg0 = a->z;
    blood_start_for_victim();
    gameplay_sfx_wrapper(20, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(2, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 2, 0);
    actor_set_velocity_from_opponent(g_current_controller, a, 0x4F333);
    animation_select_stream(0, 28);
    animation_advance((byte *)a);
    controller_wait(2);
    animation_advance((byte *)a);
    controller_wait(6);
    g_current_controller->args[6] = 10;
    do {
        controller_wait(1);
        { int v = a->velocity_x; actor_set_velocity_from_opponent(g_current_controller, a, abs(v) - (ABS(v) >> 6)); }
    } while (--g_current_controller->args[6]);
    actor_clear_motion(a);
    action_exit(a);
}

void reaction_delayed_push_back(void)
{
    reaction_preamble(0, 0, 0, 0);
    controller_wait(4);
    monk_drop_weapon(g_current_controller->actor);
    animation_play_primary(6U, 0x20);
    action_exit(g_current_controller->actor);
}

/* May divert via 800533C8 before the wait. On resumption read the
 * render direction after any intervening changes. */
void reaction_delayed_stumble(void)
{
    if (stage_id == 8)
        sfx_play_kind_sound(16, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    else
        sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 0, 0);
    controller_wait(8);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->arg0 = 0x56666;
    else
        g_current_controller->arg0 = -0x56666;
    monk_drop_weapon(g_current_controller->actor);
    player_set_horizontal_velocity((byte *)g_current_controller->actor, g_current_controller->arg0);
    animation_play_primary(6, 0x20);
    action_exit(g_current_controller->actor);
}

void reaction_lie_and_wait(void)
{
    reaction_preamble(0, 0, 1, 0);
    animation_start_primary(0x1E);
    controller_wait(4);
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(0x2EE0);
    action_exit(g_current_controller->actor);
}

void reaction_airborne_launch(void)
{
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, 0, 0, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x64CCC, -0xB47AE, 0x8EE1, 4, 0x1E);
    fighter_land_hard();
}

void reaction_light_stagger_second_sound(void)
{
    Actor *temp_v1;

    sfx_play_kind_sound(0x15, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x1CCCC);
    animation_play_primary(4U, 0x1C);
    action_exit(g_current_controller->actor);
}

void reaction_sweep_armed(void)
{
    Actor *actor;

    reaction_preamble(0, 0, 1, 0);
    sfx_play_random_kind_sound(0x13, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_kind_sound(9, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    actor = g_current_controller->actor;
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y;
    RESUME(reaction_sweep_fall);
}

void reaction_sweep_fall_disarmed(void)
{
    monk_drop_weapon(g_current_controller->actor);
    sfx_play_hit_5_or_6();
    if (g_current_controller != g_player_controller)
    {
        sfx_play_hit_7_or_8();
    }
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    reaction_run_launch();
}

void reaction_light_hit(void)
{
    g_current_controller->hit_streak++;
    sfx_play_hit_5_or_6();
    sfx_play_random_kind_sound(2, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    if (g_current_controller->hit_streak >= 3)
        monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_light_hit_airborne, 1, (int)reaction_limit_streak_6_4);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    blood_start_for_victim();
    animation_play_primary(4, 0x1C);
    action_exit(g_current_controller->actor);
}

void reaction_light_hit_by_stance(void)
{
    g_current_controller->hit_streak++;
    sfx_play_random_kind_sound(19, 2, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_light_hit_airborne, 1, (int)D_80052D54);
    if (g_current_controller->actor->kind == 11) {
        g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y + 0x3C00;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, D_80062010);
    }
    if ((u16)fighter_is_low() == 0x8000)
        animation_play_primary(3, 7);
    else
        animation_play_primary(4, 0x1D);
    action_exit(g_current_controller->actor);
}

void reaction_light_hit_airborne(void)
{
    Controller *c;
    sfx_play_hit_5_or_6();
    if (g_current_controller != g_player_controller)
        sfx_play_hit_7_or_8();
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    c = g_current_controller;
    c->action = 0x619;
    g_current_controller = c;
    reaction_push_attacker_from_corner(2);
    if ((g_current_controller->trait_flags & 0x200) && g_current_controller->combo_hits >= 4) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0x32666, -0xF0A3, 0xF0A3, 5, 30);
    } else {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0x2B333, -0x5A3D7, 0x6947, 5, 30);
    }
    fighter_land_knockdown();
}

void reaction_push_attacker_velocity(void)
{
    actor_push_from_opponent(0x30000, 0x30000, 0);
}

void reaction_knockdown(void)
{
    if ((g_current_controller->trait_flags & 0x200) && g_current_controller->combo_hits >= 4) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0x32666, -0xF0A3, 0xF0A3, 5, 0x1E);
    } else {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0x32666, -0x5A3D7, 0x7851, 5, 0x1E);
    }
    fighter_land_knockdown();
}

void reaction_stumble_with_cry(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void reaction_shake_push_then_stumble(void)
{
    if (g_current_controller->opponent_actor->kind == 0xF)
{
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    camera_shake_one_tick();
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x39999);
    animation_play_primary(4U, 0x1D);
    g_current_controller->arg0 = 0x2B333;
    reaction_stumble();
}

void reaction_hard_push_then_stumble(void)
{
    if (g_current_controller->opponent_actor->kind == 0xF)
{
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y + 0x2800;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x56666);
    animation_play_primary(4U, 0x1D);
    g_current_controller->arg0 = 0x1CCCC;
    reaction_stumble();
}

void reaction_double_push(void)
{
    Actor *actor = g_current_controller->actor;
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, 0);
    if (g_current_controller->opponent_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x2B333);
    else
        player_set_horizontal_velocity((byte *)actor, 0x2B333);
    animation_play_primary(4, 0x1D);
    if (g_current_controller->opponent_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x1CCCC);
    else
        player_set_horizontal_velocity((byte *)actor, 0x1CCCC);
    animation_play_primary(6, 0x20);
    action_exit(g_current_controller->actor);
}

void reaction_double_push_shake(void)
{
    Actor *actor = g_current_controller->actor;
    sfx_play_panned(0x1CB, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    camera_shake_one_tick();
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, 0);
    if (g_current_controller->opponent_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x39999);
    else
        player_set_horizontal_velocity((byte *)actor, 0x39999);
    animation_play_primary(4, 0x1D);
    if (g_current_controller->opponent_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x48000);
    else
        player_set_horizontal_velocity((byte *)actor, 0x48000);
    animation_play_primary(6, 0x20);
    action_exit(g_current_controller->actor);
}

void reaction_shake_and_stumble(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    camera_shake_one_tick();
    g_current_controller->arg0 = 0x2B333;
    reaction_stumble();
}
