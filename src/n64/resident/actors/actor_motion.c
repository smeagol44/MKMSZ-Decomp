/* Small position and velocity changes applied to one actor. */
#include "action_calls.h"
#include "actors.h"
#include "motion_status.h"

extern void actor_flip_and_offset(byte *actor, short x, short y);
extern int stage_id;
extern byte input_map_somersault[];
extern void fighter_land_vertical_jump(void);
#define IN_UPDRAFT(c) (*(short *)((byte *)(c) + 0x6D4))
extern int actor_bottom_pixels(Actor *a);
extern short field_800EEC20;
typedef struct { byte pad0[0x14]; int velocity_x; byte pad18[0x40]; int saved_velocity_x; } Mover;
extern int controller_opponent_side(Controller *);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void actor_flip_facing(byte *actor);

int controller_motion_status(void *unused)
{
    if (g_current_controller->airborne_ticks)
        return MOTION_STATUS_ACTIVE;
    return MOTION_STATUS_CLEAR;
}

void actor_align_bottom_to_floor_line(Actor *a)
{
    int floor_y;
    int d = actor_bottom_pixels(a);
    floor_y = field_800EEC20;
    *(u16 *)&a->y += floor_y - d;
}

void actor_set_velocity_toward_opponent(Controller *c, byte *actor, int v)
{
    if ((u16)controller_opponent_side(c) == 0x4000)
        player_set_horizontal_velocity(actor, -v);
    else
        player_set_horizontal_velocity(actor, v);
}

void actor_face_x(Actor *actor, int x)
{
    int desired;
    if (x == actor->x)
        return;
    desired = 0;
    if (actor->x >= x)
        desired = 0x10;
    if (desired != (actor->render & 0x10))
        actor_flip_facing((byte *)actor);
}

void actor_set_velocity_from_opponent(Controller *c, Actor *a, int v)
{
    if ((u16)controller_opponent_side(c) == 0x8000)
        player_set_horizontal_velocity(a, -v);
    else
        player_set_horizontal_velocity(a, v);
}

void fighter_fall_to_floor(Actor *actor)
{
    g_current_controller->airborne_ticks = 1;
    do {
        controller_wait(1);
        if (g_current_controller->field68C) ((Process)g_current_controller->field68C)();
        animation_rate_advance();
        if (*(int *)g_current_controller->stream == 0 && stage_id == 1 && IN_UPDRAFT(g_current_controller)) {
            g_current_controller->action = 0x308;
            animation_select_stream(0, 0x1A);
            g_current_controller->stream += 4;
            animation_advance((byte *)g_current_controller->actor);
            g_current_controller->args[4] = 0;
            actor_set_input_map(g_current_controller->actor, (int)input_map_somersault);
            actor_run_airborne_motion(g_current_controller->actor, 13, 13, 13, 2, -1);
            fighter_land_vertical_jump();
            action_exit(g_current_controller->actor);
        }
    } while (actor->y < g_current_controller->floor_y && g_current_controller->airborne_ticks && !g_current_controller->rope_attached);
    g_current_controller->airborne_ticks = 0;
    actor->acceleration_y = 0;
    actor_clear_motion(actor);
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y;
}

void actor_reduce_block_push(Actor *a, int d) {
    int v = a->velocity_x;
    if (v < 0) { d = d + v; if (d > 0) d = 0; } else { d = v - d; if (d < 0) d = 0; }
    a->velocity_x = d;
    *(int *)((byte *)a + 0x58) = d;
}

void actor_slow_horizontal(Mover *m, int d)
{
    if (m->saved_velocity_x > 0) {
        m->saved_velocity_x -= d;
        if (m->saved_velocity_x < 0) m->saved_velocity_x = 0;
    } else {
        m->saved_velocity_x += d;
        if (m->saved_velocity_x > 0) m->saved_velocity_x = 0;
    }
    m->velocity_x = m->saved_velocity_x;
}

void actor_flip_and_shift_x(byte *arg0, short arg1)
{
    u16 temp_s1;

    temp_s1 = (*(u16 *)((byte *)arg0 + 0x30));
    actor_flip_and_offset(arg0, arg1, 0);
    (*(u16 *)((byte *)arg0 + 0x30)) = temp_s1;
}
