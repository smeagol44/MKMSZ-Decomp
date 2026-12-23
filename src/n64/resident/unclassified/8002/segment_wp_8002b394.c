#include "actors.h"

extern void actor_set_input_map(Actor *, int);
extern void actor_clear_motion(Actor *);
extern byte *animation_select_stream(u16, short);
extern void animation_seek_before_terminator(void);
extern int controller_opponent_side(Controller *);
extern void action_exit(Actor *);
extern void fighter_land_directional_jump(void);
extern void sfx_play_kind_sound(int, int, int, int);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void player_directional_jump_tick(void);
extern byte input_map_empty[];
extern byte input_map_somersault[];
extern short D_800C11A8;

void player_directional_jump(u16 front, u16 back, int speed, int alt)
{
    Actor *actor;
    u16 duration;
    g_current_controller->args[3] = (u32)g_current_controller->stream;
    actor = g_current_controller->actor;
    animation_select_stream(0, 0x2B);
    g_current_controller->args[5] = (u32)g_current_controller->stream;
    animation_seek_before_terminator();
    if (!(g_current_controller->args[3] < g_current_controller->args[5])
        && g_current_controller->args[3] < (u32)g_current_controller->stream && D_800C11A8)
        speed = alt;
    duration = front;
    gameplay_sfx_wrapper(0x13, 0, sfx_pan_from_view());
    sfx_play_kind_sound(8, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    if (!(actor->render & 0x10)) duration = back;
    actor_clear_motion(actor);
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    if (g_current_controller->action != 0x30D)
        actor_set_input_map(g_current_controller->actor, (int)input_map_somersault);
    g_current_controller->action = 0x308;
    if ((controller_opponent_side(g_current_controller) & 0xFFFF) == 0x8000) speed = -speed;
    g_current_controller->args[4] = (u32)player_directional_jump_tick;
    g_current_controller->args[7] = 5;
    actor_run_airborne_motion(actor, speed, -0xB47AE, 0x7851, 2, duration);
    fighter_land_directional_jump();
    action_exit(actor);
}
