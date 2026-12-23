#include "draw_brightness.h"
#include "action_calls.h"
extern byte field_8009F988[], field_8009F9E8[];
extern int field_800EEC1C, field_802C0FF0, field_8009F748[];
extern short field_802C1A04, field_800C11F8, field_802ECE18, field_800BF2EE;
extern u16 field_8009FA7C[], field_802C184E, field_802ECCC4, field_802909C0, field_802C1BF8;
extern Actor *actor_802E83DC;
extern void fighter_loop_idle(void), throw_action_process(void), fighter_set_start_x(Actor *),
    animation_start_primary(short);
extern int fighter_wall_behind(Controller *, int, int);
extern void fighter_land_vertical_jump(void);
extern void dispatch_stage_loader(void);
void actor_shift_x_with_kind_11_wrap(void)
{
    Actor *a = g_current_controller->actor;
    Actor *left,*right;
    a->x = (u32)a->x - 0x19000;
    left = g_current_controller->actor;
    if (left->kind == 11) {
        if (left->x < 0x5d00) left->x += 0x32000;
        right = g_current_controller->actor;
        if (right->x > 0x333cb) right->x -= 0x32000;
    }
}
void fighter_wait_for_gameplay(void)
{
    actor_clear_motion(g_current_controller->actor);
    fighter_loop_idle();
    if (field_800EEC1C) {
        actor_set_input_map(g_current_controller->actor, (int)field_8009F988);
        field_800BF308 = 1;
    }
    do {
        controller_wait(1);
        animation_rate_advance();
    } while (!field_802C1A04 || field_800EEC1C);
    actor_set_input_map(g_current_controller->actor, (int)field_8009F9E8);
    field_800BF308 = 0;
}
void enemy_try_throw_counter(Controller *c)
{
    if ((c->trait_flags & 0x100) && random_permille(field_8009FA7C[difficulty]) != 0x4000 &&
        c->action != 0x610 && fighter_wall_behind(c, 200, 1) != 0x8000) {
        field_802C194C = g_player_controller;
        actor_install_reaction((int)throw_action_process, c);
        controller_wait(8);
        action_exit(g_current_controller->actor);
    }
}
void opponent_enter_mirrored(void)
{
    if (field_802C184E != field_802ECCC4 && (field_802909C0 != 6 || (field_802C1BF8 ^ 1) == 0))
        field_802C184E = field_802ECCC4;
    actor_802E83DC->texture_copy = 0x21;
    actor_802E83DC->tag = 2;
    actor_802E83DC->layer = field_802C0FF0;
    actor_802E83DC->body_height = field_8009F748[actor_802E83DC->kind];
    fighter_set_start_x(actor_802E83DC);
    g_current_controller->actor = actor_802E83DC;
    animation_start_primary(0);
}
void fighter_vertical_jump(u32 entry)
{
    gameplay_sfx_wrapper(0x13, 0, sfx_pan_from_view());
    sfx_play_kind_sound(8, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    g_current_controller->action = 0x30a;
    animation_select_stream(0, 0x16);
    g_current_controller->stream += 4;
    animation_advance((byte *)g_current_controller->actor);
    g_current_controller->args[4] = entry;
    actor_run_airborne_motion(g_current_controller->actor, 0, -0xb47ae, 0x7851, 4, -1);
    fighter_land_vertical_jump();
    action_exit(g_current_controller->actor);
}
void stage_reload_with_fade(void)
{
    field_800C11F8 = 1;
    field_802ECE18 = 0x1a;
    if (g_current_controller->arg0) {
        controller_clone_alloc(0x101, stage_fade_out);
        while (controller_find_masked(0x101, 0xffff))
            controller_wait(2);
    }
    field_800BF2EE = 0;
    dispatch_stage_loader();
}
void fighter_show_landing(void)
{
    int sound;
    g_current_controller->action = 0x304;
    sound = (-(random_permille(500) != 0x8000) & 0x37) | 0x36;
    gameplay_sfx_wrapper(sound, 0, sfx_pan_from_view());
    animation_select_stream(0, 0x1a);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
}
