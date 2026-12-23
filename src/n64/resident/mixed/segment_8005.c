/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
extern void reaction_push_attacker_from_corner(int threshold);
extern void fighter_land_knockdown(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void func_800572C4(Actor *);
extern void func_80057478(Actor *);
extern void func_80053028(int, int, int, int);
extern void hit_spawn_blood(void);
extern void animation_play_primary(u16 ticks, short index);
extern void animation_start_primary(short index);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void reaction_run_light_stagger(void);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void reaction_run_launch(void);
extern void func_800556A4(void);
extern void history_push_attack(void);
extern void func_80057884(void);
extern void func_80057A7C(void);
extern void func_80052E88(void);
extern void reaction_block_stun(int, int);
extern void func_80057AD0(void);
extern void reaction_block_shake(int, int, int);
extern void func_80052E68(void);
extern void reaction_block_standard(int value);
extern void func_80052E40(void);
extern u16 field_802E82B0;
extern void animation_seek_before_terminator(void);
extern void func_800532F8(void);

extern void func_80055E34(void);
extern int controller_opponent_side(Controller *);
extern void hit_blood_start(void);
extern void emit_particles_at_owner(void);
extern void fighter_get_up(int);
extern void func_80052D54(void);
extern void reaction_light_hit_airborne(void);
extern void fighter_land_vertical_jump(void);
extern void func_8005ABD0(void);
extern void actor_flip_facing(byte *actor);
extern void actor_prioritize_current_draw(void);

extern void throw_victim_slide_out(void);

void func_80050198(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    reaction_push_attacker_from_corner(3);
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x32666, -0x5A3D7, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void func_80050590(void)
{
    Actor *temp_v1;

    sfx_play_kind_sound(0x10, 0, sfx_pan_from_view(), g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    hit_spawn_blood();
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    func_80053028(0, 0, 4, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0xE666, -0xB47AE, 0x5A3D, 5, 0x1E);
    fighter_land_hard();
}

void func_80051028(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void func_80051218(void)
{
    func_80053028(0, 0, 0, 0);
    controller_wait(4);
    func_800572C4(g_current_controller->actor);
    animation_play_primary(6U, 0x20);
    action_exit(g_current_controller->actor);
}

void func_800513AC(void)
{
    func_80053028(0, 0, 1, 0);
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
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, 0, 0, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x64CCC, -0xB47AE, 0x8EE1, 4, 0x1E);
    fighter_land_hard();
}

void func_800514F0(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    func_80053028(2, 0, 0, 0);
    g_current_controller->action = 0x502;
    action_exit(temp_s0);
}

void func_80051548(void)
{
    sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    reaction_run_light_stagger();
}

void func_800515BC(void)
{
    sfx_play_kind_sound(0x15, 0, sfx_pan_from_view(), g_current_controller->actor->field78);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    reaction_run_light_stagger();
}

void func_800516B4(void)
{
    Actor *temp_v1;

    sfx_play_kind_sound(0x15, 0, sfx_pan_from_view(), g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x1CCCC);
    animation_play_primary(4U, 0x1C);
    action_exit(g_current_controller->actor);
}

void func_80051DA0(void)
{
    gameplay_sfx_wrapper(0x14, 0, (int) sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_800556A4();
    func_80053028(0, (int) reaction_airborne_knockdown, 0, 0);
    g_current_controller->action = 0x507;
    reaction_run_launch();
}

void func_80052C74(void)
{
    func_800572C4(g_current_controller->actor);
    func_80053028(0, 0, 1, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x48000, -0x4B333, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void func_800532B4(u16 arg0)
{
    Controller *temp_s0;
    Controller *temp_v0;

    temp_s0 = g_current_controller;
    temp_v0 = temp_s0->field640;
    g_current_controller = temp_v0;
    temp_v0->field6C4 = arg0;
    history_push_attack();
    g_current_controller = temp_s0;
}

void func_800532F8(void)
{
    func_800572C4(g_current_controller->actor);
    func_80057A7C();
    if (g_current_controller != g_player_controller)
{
        func_80057884();
    }
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x48000, -0x2D1EB, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void func_8005338C(void)
{
    reaction_push_attacker_from_corner(1);
    func_800572C4(g_current_controller->actor);
    reaction_airborne_knockdown();
}

void func_80053758(void)
{
    func_80057AD0();
    func_80053028(1, 0, 0, (int) func_80052E88);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x48000);
    reaction_block_stun(4, 2);
}

void func_800537B4(void)
{
    func_80053028(1, 0, 0, 0);
    func_80057AD0();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x64CCC);
    reaction_block_shake(0xC, 3, 2);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void func_80053828(void)
{
    func_80057AD0();
    reaction_block_standard((int) func_80052E68);
}

void func_800538F0(void)
{
    func_80057AD0();
    func_80053028(1, 0, 0, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, -0x2B333);
    reaction_block_stun(3, 2);
}

void func_80053988(void)
{
    func_80057AD0();
    func_80053028(1, 0, 0, (int) func_80052E88);
    reaction_block_stun(1, 2);
}

void func_800539CC(void)
{
    func_80053028(1, 0, 0, (int) func_80052E88);
    reaction_block_stun(1, 2);
}

void func_80053A08(void)
{
    func_80057AD0();
    func_80053028(1, 0, 0, (int) &func_80052E40);
    reaction_block_stun(2, 2);
}

void func_80054680(void)
{
    Actor *temp_v0;

    if (((field_802E82B0 != 0) & (field_802E82B0 != 3)) && (field_802E82B0 != g_current_controller->type))
{
        temp_v0 = g_current_controller->actor;
        temp_v0->flags &= ~0x10;
loop_3:
        controller_wait(0x40);
        goto loop_3;
    }
}

void func_80054774(int arg0, short arg1)
{
    byte *temp_v0;

    animation_select_stream(0U, arg1);
    g_current_controller->args[6] = (u32) (g_current_controller->stream - 4);
    animation_seek_before_terminator();
    g_current_controller->stream -= 4;
    do {
        animation_advance((byte *) g_current_controller->actor);
        controller_wait(arg0 & 0xFFFF);
        temp_v0 = g_current_controller->stream - 8;
        g_current_controller->stream = temp_v0;
    } while (temp_v0 != g_current_controller->args[6]);
}

void func_80054B20(void)
{
    Actor *temp_v1;

    hit_spawn_blood();
    func_800556A4();
    sfx_play_random_kind_sound(0x11, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, (int) &func_800532F8, 0, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    animation_select_stream(0U, 0x1C);
    g_current_controller->args[6] = (u32) g_current_controller->stream;
    g_current_controller->stream += 0xC;
    animation_advance((byte *) g_current_controller->actor);
    controller_wait(3);
    g_current_controller->stream = (byte *) g_current_controller->args[6];
    animation_play_phase(4U);
    action_exit(g_current_controller->actor);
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

void reaction_heavy_launch(void)
{
    Actor *temp_a0;

    temp_a0 = g_current_controller->actor;
    temp_a0->flags |= 0x800;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x39999, -0x7851E, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void func_80055364(void)
{
    Actor *temp_v1;
    Actor *temp_v1_2;

    hit_spawn_blood();
    func_800556A4();
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, (int) &func_800532F8, 2, (int) func_80052E88);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    temp_v1_2 = g_current_controller->actor;
    temp_v1_2->flags |= 0x800;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x1CCCC, -0x90000, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void reaction_long_launch(void)
{
    Actor *temp_a0;

    hit_spawn_blood();
    func_800556A4();
    sfx_play_random_kind_sound(0x11, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, 0, 2, 0);
    temp_a0 = g_current_controller->actor;
    temp_a0->flags |= 4;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x90000, -0x7851E, 0x7851, 5, 0x1E);
    fighter_land_knockdown();
}

void func_80055730(void)
{
    animation_select_stream(0U, 0x1C);
    g_current_controller->stream += 4;
    animation_play_phase(4U);
    controller_wait(8);
    action_exit(g_current_controller->actor);
}

void action_play_counted_sequence(void)
{
    g_current_controller->action = 0x620;
    animation_select_stream(0U, 0x25);
    animation_advance_counted(5, 0x10);
    action_exit(g_current_controller->actor);
}

void func_80055C60(void)
{
    func_80057AD0();
    func_80053028(1, 0, 0, (int) func_80052E68);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x44666);
    reaction_block_stun(3, 2);
}

void func_80055CBC(void)
{
    func_80053028(1, 0, 0, (int) func_80052E68);
    func_80057AD0();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x52CCC);
    reaction_block_stun(3, 3);
}

void func_80055D18(void)
{
    func_80053028(1, (int) reaction_airborne_knockdown, 0, (int) func_80052E68);
    func_80057AD0();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void func_80055D78(void)
{
    func_80053028(1, (int) reaction_airborne_knockdown, 0, (int) func_80052E68);
    func_80057AD0();
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void func_80055DD8(void)
{
    func_80057AD0();
    func_80053028(1, 0, 0, (int) func_80055E34);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void func_80055E9C(void)
{
    func_80057AD0();
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void func_80057B04(void)
{
    sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    func_80053028(0, 0, 1, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x39999, -0x5A3D7, 0x8EE1, 5, 0x1E);
    fighter_land_knockdown();
}

void func_80057C14(void)
{
    sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    func_80053028(0, 0, 1, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, -0x39999, -0x5A3D7, 0x8EE1, 5, 0x1E);
    fighter_land_knockdown();
}

void func_80057DFC(void)
{
    Actor *temp_s1;
    Controller *controller;
    int var_s0;

    temp_s1 = g_current_controller->actor;
    controller = controller_clone_alloc(0x100, emit_particles_at_owner);
    var_s0 = 0;
    controller->field680 = 0xA;
    controller->field684 = g_player_controller;
    sfx_play_random_sound(0x154, 3, 0, sfx_pan_from_view());
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    animation_select_stream(0U, 0x20);
    actor_set_velocity_from_opponent(g_current_controller, temp_s1, 0x10000);
    do {
        animation_advance((byte *) temp_s1);
        controller_wait(5);
        var_s0 += 1;
    } while (var_s0 < 0xC);
    actor_clear_motion(temp_s1);
    action_exit(temp_s1);
}

void func_80057EDC(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_800556A4();
    actor_set_velocity_from_opponent(g_current_controller, temp_s0, 0x60000);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0xD, -0xA570A, 0x8EE1, 5, 0x1E);
    func_800556A4();
    fighter_land_knockdown();
}

void func_80057FF0(void)
{
    if (g_current_controller->field63C->field78 == 0xE)
{
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void func_80058134(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->arg0 = 0x39999;
    reaction_stumble();
}

void func_800581E4(void)
{
    if (g_current_controller->field63C->field78 == 0xF)
{
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    func_800556A4();
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x39999);
    animation_play_primary(4U, 0x1D);
    g_current_controller->arg0 = 0x2B333;
    reaction_stumble();
}

void func_80058354(void)
{
    if (g_current_controller->field63C->field78 == 0xF)
{
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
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

void func_80058884(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x28000);
    animation_play_primary(4U, 0x20);
    action_exit(temp_s0);
}

void func_80058930(void)
{
    func_80053028(0, 0, 1, 0);
    sfx_play_kind_sound(0x10, 0, sfx_pan_from_view(), g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0xACCCC, 0x4B333, 0x7851, 5, 0x1E);
    func_800556A4();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x48000, -0x5A3D7, 0x7851, 5, 0x4A);
    fighter_get_up(0x21);
}

void func_80058BA8(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    func_800556A4();
    g_current_controller->arg0 = 0x2B333;
    reaction_stumble();
}

void func_80058C60(void)
{
    sfx_play_kind_sound(0x10, 0, sfx_pan_from_view(), g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    func_800556A4();
    func_80053028(0, 0, 2, (int) func_80052E88);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x56666, -0x875C2, 0x8EE1, 5, 0x1E);
    fighter_land_knockdown();
}

void func_80058D88(void)
{
    func_80053028(0, (int) &reaction_light_hit_airborne, 0, (int) func_80052D54);
    sfx_play_random_kind_sound(0x13, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y + 0x2800;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x2B333);
    animation_play_primary(4U, 0x1D);
    action_exit(g_current_controller->actor);
}

void func_80058EB0(void)
{
    func_800556A4();
    sfx_play_random_kind_sound(0x13, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(4, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_80053028(0, 0, 1, 0);
    g_current_controller->action = 0x61E;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, -0x32666, -0x7851E, 0x5A3D, 4, 0x2E);
    g_current_controller->action = 0;
    fighter_land_knockdown();
}

void func_80059208(void)
{
    gameplay_sfx_wrapper(0x1E5, 0, (int) sfx_pan_from_view());
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    func_800556A4();
    func_80053028(0, (int) reaction_airborne_knockdown, 1, 0);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x48000, -0x4B333, 0x6947, 5, 0x1E);
    func_800556A4();
    fighter_land_hard();
}

void func_8005AB38(void)
{
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0x168F5, 0x7851, 0xFFF, -1);
    fighter_land_vertical_jump();
    action_exit(g_current_controller->actor);
}

void func_8005AC2C(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    func_8005ABD0();
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(temp_s0, 0x2B333, -0x5A3D7, 0x7851, 4, -1);
    fighter_land_knockdown();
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
    award_scaled_experience(field_802C194C, 0xC);
    controller = g_current_controller;
    temp_s2 = controller->actor;
    temp_a0 = field_802C194C->actor;
    g_current_controller = field_802C194C;
    field_802C194C->actor = temp_a0;
    func_800572C4(temp_a0);
    func_80057478(g_current_controller->actor);
    g_current_controller = controller;
    controller->actor = temp_s2;
    throw_prepare_ground_pair(temp_s1);
    temp_v1 = field_802C194C->actor;
    temp_v1->flags |= 0x8000;
    animation_play_throw_start(3U);
    controller_wait(3);
    animation_step_pair();
    controller_wait(8);
    temp_a0_2 = field_802C194C->actor;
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
