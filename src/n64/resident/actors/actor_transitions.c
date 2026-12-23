#include "draw_brightness.h"
#include "action_calls.h"
extern byte input_map_empty[], input_map_standing[];
extern int gameplay_hold, front_layer, body_height_by_kind[];
extern short gameplay_started, stage_reload_pending, game_mode, player_buttons;
extern u16 field_8009FA7C[], field_802C184E, field_802ECCC4, field_802909C0, field_802C1BF8;
extern Actor *second_fighter_actor;
extern void fighter_loop_idle(void), throw_action_process(void), fighter_set_start_x(Actor *),
    animation_start_primary(short);
extern int fighter_wall_behind(Controller *, int, int);
extern void fighter_land_vertical_jump(void);
extern void dispatch_stage_loader(void);
void actor_shift_left_with_water_god_wrap(void)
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
    if (gameplay_hold) {
        actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
        special_lock = 1;
    }
    do {
        controller_wait(1);
        animation_rate_advance();
    } while (!gameplay_started || gameplay_hold);
    actor_set_input_map(g_current_controller->actor, (int)input_map_standing);
    special_lock = 0;
}
void enemy_try_throw_counter(Controller *c)
{
    if ((c->trait_flags & 0x100) && random_permille(field_8009FA7C[difficulty]) != 0x4000 &&
        c->action != 0x610 && fighter_wall_behind(c, 200, 1) != 0x8000) {
        throw_victim = g_player_controller;
        actor_install_reaction((int)throw_action_process, c);
        controller_wait(8);
        action_exit(g_current_controller->actor);
    }
}
void opponent_enter_mirrored(void)
{
    if (field_802C184E != field_802ECCC4 && (field_802909C0 != 6 || (field_802C1BF8 ^ 1) == 0))
        field_802C184E = field_802ECCC4;
    second_fighter_actor->texture_copy = 0x21;
    second_fighter_actor->tag = 2;
    second_fighter_actor->layer = front_layer;
    second_fighter_actor->body_height = body_height_by_kind[second_fighter_actor->kind];
    fighter_set_start_x(second_fighter_actor);
    g_current_controller->actor = second_fighter_actor;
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
    stage_reload_pending = 1;
    game_mode = 0x1a;
    if (g_current_controller->arg0) {
        controller_clone_alloc(0x101, stage_fade_out);
        while (controller_find_masked(0x101, 0xffff))
            controller_wait(2);
    }
    player_buttons = 0;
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
