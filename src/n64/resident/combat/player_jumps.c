/* Player jumps, somersaults, air strikes and landings. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "actors.h"
#include "restart.h"

extern void fighter_land_vertical_jump(void);
extern void controller_wait(int);
extern byte *animation_select_stream(u16, short);
extern int animation_advance(byte *);
extern Controller *player_find_nearest_opponent(void);
extern void actor_face_opponent(Actor *);
extern void actor_restore_normal_input(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern int random_permille(int);
extern short D_802ECD80;
void actor_clear_motion(Actor *a);
void fighter_land_directional_jump(void);
extern void sfx_play_player_1b_or_1c(void);
extern void fighter_show_in_front(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern u16 player_poll_air_strike(int, int, int, int, int);
extern u16 fighter_hang_or_land(Actor *, int);
extern void fighter_fall_to_floor(Actor *);
extern void sfx_play_player_2_or_1d(void);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void fighter_land_and_exit(void);
extern int controller_is_player(void);
extern void sfx_play_every_eighth_tick(void);
extern void actor_set_input_map(Actor *, int);
extern byte input_map_empty[];
extern void actor_prioritize_current_draw(void);
extern u16 strike_query(int a, u16 b);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern int *strike_lists_by_kind[];
extern void actor_render_descriptor_bind(Actor *a, u32 *entry);
extern void animation_seek_before_terminator(void);
extern int controller_opponent_side(Controller *);
extern void action_exit(Actor *);
extern void sfx_play_kind_sound(int, int, int, int);
extern void player_directional_jump_tick(void);
extern byte input_map_somersault[];
extern short D_800C11A8;
#define CHOOSE(actionId, index, count, animation) { \
    g_current_controller->action = actionId; \
    other = player_find_nearest_opponent(); \
    if (other) { \
        int x = other->actor->x; \
        int player = g_player_controller->actor->x; \
        if ((x - player < 0 ? player - x : x - player) < 0x19000 || (other->trait_flags & 0x200)) \
            actor_face_opponent(actor); \
    } \
    sfx_play_player_1b_or_1c(); \
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind); \
    g_current_controller->strike_index = index; \
    g_current_controller->args[2] = 4; \
    result = player_poll_air_strike(index, count, 3, 0x7851, animation); \
}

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

void player_directional_jump_tick(void)
{
    if (controller_is_player() == 0x4000) {
        Process f = (Process)g_current_controller->field680;
        if (f) f();
    } else {
        sfx_play_every_eighth_tick();
        if ((int)g_current_controller->actor->velocity_y > 0) {
            int yy = *(short *)&g_current_controller->actor->y;
            int fy = g_current_controller->floor_y;
            if (((fy - yy) < 0 ? (yy - fy) : (fy - yy)) < 20) {
                actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
                g_current_controller->field68C = 0;
            }
        }
    }
}

int action_run_strike_window(u16 mode, u16 ticks, u16 action, short index, u16 count, u16 sel)
{
    Actor *actor = g_current_controller->actor;

    switch (mode) {
    case 2:
        action_begin(actor);
        if (index >= 0)
            animation_select_stream(0, index);
        break;
    case 3:
        action_begin(actor);
        animation_select_stream(1, index);
        break;
    case 1:
        action_begin(actor);
        actor_prioritize_current_draw();
        if (index >= 0)
            animation_select_stream(0, index);
        break;
    case 0:
        action_begin(actor);
        break;
    }
    g_current_controller->action = action;
    animation_play_phase(ticks);
    do {
        if (strike_query(strike_lists_by_kind[actor->kind][sel], 0) == 0x8000)
            return 0x8000;
        controller_wait(1);
    } while (--count);
    return 0x4000;
}

void fighter_land_vertical_jump(void)
{
    u32 *p;
    Controller *c;
    u32 off;

    g_current_controller->action = 0x304;
    if (D_802ECD80)
        gameplay_sfx_wrapper(0xE9, 0, sfx_pan_from_view());
    else
        gameplay_sfx_wrapper((-(random_permille(500) != 0x8000) & 0x37) | 0x36, 0, sfx_pan_from_view());
    animation_select_stream(0, 0x16);
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    g_current_controller->stream = (byte *)g_current_controller->args[6];
    animation_select_stream(0, 0x16);
    p = (u32 *)g_current_controller->stream;
    g_current_controller->stream = (byte *)(p + 1);
    off = *p;
    actor_render_descriptor_bind(g_current_controller->actor, (u32 *)(g_current_controller->actor->base + off));
    controller_wait(3);
    c = player_find_nearest_opponent();
    if (c && (c->trait_flags & 0x200))
        actor_face_opponent(g_current_controller->actor);
}

void fighter_land_directional_jump(void)
{
    Controller *c;
    int sound;
    g_current_controller->action = 0x304;
    c = player_find_nearest_opponent();
    if (c && (c->trait_flags & 0x200)) actor_face_opponent(g_current_controller->actor);
    if (D_802ECD80) gameplay_sfx_wrapper(0xE9, 0, sfx_pan_from_view());
    else {
        sound = (-(random_permille(500) != 0x8000) & 0x37) | 0x36;
        gameplay_sfx_wrapper(sound, 0, sfx_pan_from_view());
    }
    animation_select_stream(0, 0x1A);
    actor_restore_normal_input();
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
}

void player_vertical_jump_attack(int choice)
{
    Actor *actor = g_current_controller->actor;
    Controller *other;
    u32 step, phase;
    register u16 result __asm__("$3");

    /* All known calls choose 0 or 1. For other values the stock test
     * uses the incoming low half of v1, untouched by the entry loads. */
    __asm__("" : "=r"(result) : "r"(actor), "r"(g_current_controller));
    switch ((u16)choice) {
    case 0:
        CHOOSE(0x10C, 9, 15, 0x18);
        break;
    case 1:
        CHOOSE(0x10B, 10, 16, 0x17);
        break;
    }
    if ((u16)result == 0x8000) {
        g_current_controller->action = 0x609;
        step = actor->acceleration_y;
        phase = actor->velocity_y;
        actor->velocity_y = 0;
        actor->acceleration_y = 0;
        if ((u16)fighter_hang_or_land(actor, 8) == 0x4000) {
            actor->acceleration_y = step;
            actor->velocity_y = phase;
            g_current_controller->field68C = 0;
            g_current_controller->stream += 4;
            actor->acceleration_y = 0xD28F;
            fighter_fall_to_floor(actor);
        }
    }
    fighter_land_vertical_jump();
    action_exit(actor);
}

void player_somersault_kick(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *c = player_find_nearest_opponent();
    int d;
    if (c) {
#define ABS(x) ((x) < 0 ? -(x) : (x))
        if (ABS(c->actor->x - g_player_controller->actor->x) < 0x19000 || (c->trait_flags & 0x200))
            actor_face_opponent(actor);
    }
    sfx_play_player_1b_or_1c();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    g_current_controller->strike_index = 11;
    g_current_controller->action = 0x200;
    g_current_controller->args[2] = 4;
    if (player_poll_air_strike(11, 15, 3, 0x7851, 0x19) == 0x8000) {
        fighter_show_in_front();
        g_current_controller->action = 0x60C;
        actor_clear_motion(actor);
        if (fighter_hang_or_land(actor, 8) == 0x4000) {
            g_current_controller->field68C = 0;
            actor->acceleration_y = 0xB47A;
            fighter_fall_to_floor(actor);
        }
    }
    fighter_land_directional_jump();
}

void player_somersault_punch(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *c = player_find_nearest_opponent();
    int d;
    if (c) {
#define ABS(x) ((x) < 0 ? -(x) : (x))
        if (ABS(c->actor->x - g_player_controller->actor->x) < 0x19000 || (c->trait_flags & 0x200))
            actor_face_opponent(actor);
    }
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    g_current_controller->strike_index = 12;
    g_current_controller->action = 0x201;
    g_current_controller->args[2] = 4;
    if (player_poll_air_strike(12, 16, 3, 0x7851, 0x18) == 0x8000) {
        g_current_controller->action = 0x60C;
        actor_clear_motion(actor);
        if (fighter_hang_or_land(actor, 8) == 0x4000) {
            g_current_controller->field68C = 0;
            actor->acceleration_y = 0xB47A;
            fighter_fall_to_floor(actor);
        }
    }
    g_current_controller->action = 0x60C;
    fighter_land_directional_jump();
}

void special_fall_after_air_special(void)
{
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0, 0x7851, 0xFFF, -1);
    RESUME(fighter_land_and_exit);
}

void fighter_drop_from_air_and_exit(void)
{
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0x168F5, 0x7851, 0xFFF, -1);
    fighter_land_vertical_jump();
    action_exit(g_current_controller->actor);
}
