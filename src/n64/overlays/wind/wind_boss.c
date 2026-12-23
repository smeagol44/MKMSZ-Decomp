/* Wind: boss encounter. */
#include "action_calls.h"
#include "restart.h"
#include "actors.h"
#include "wind_facing.h"

extern byte input_map_empty[];
extern void fighter_show_in_front(void);
extern void actor_apply_normal_palette(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void wind_boss_decide();
extern int field_802F60AC;
extern int controller_opponent_side(Controller *);
typedef struct {
    byte pad[0x38];
    int strike14;
} ActionView38;
extern ActionView38 *strike_lists_by_kind[];
extern int strike_query(int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern u16 strike_was_blocked;
extern void controller_wait(int ticks);
extern byte *animation_select_stream(u16 bank, short index);
extern void actor_face_opponent(Actor *actor);
extern void wind_boss_hover(int *vel, int target, int count);
extern void wind_boss_answer_ice(u32 a, u32 b);
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern void wind_boss_retreat(int *, int);
extern void wind_boss_dash(int, int);
extern int random_uniform(unsigned int n);

void wind_boss_face_player(void)
{
    Actor *actor = g_current_controller->actor;
    short desired = 0x10;
    int side = (u16)controller_opponent_side(g_current_controller);
    if (side == 0x8000) desired = 0;
    else if (!side) return;
    if ((u16)desired != (actor->render & 0x10)) {
        animation_select_stream(0, 3);
        animation_play_phase(4);
        animation_select_stream(1, 0);
    }
}

void wind_boss_hover(int *vel, int target, int count)
{
    Actor *actor = g_current_controller->actor;
    int i;
    int y;

    y = actor->y;
    if (y < target - 0x1200 || y > target + 0x1200) {
        for (i = 0; i < count; i++) {
            y = actor->y;
            actor->velocity_y = (target - y) << 3;
            controller_wait(1);
        }
    } else {
        for (i = 0; i < count; i++) {
            actor->velocity_y = *vel;
            y = actor->y;
            if (*vel < 0 && y < target - 0x1000) {
                *vel = -*vel;
            }
            if (*vel > 0 && y > target + 0x1000) {
                *vel = -*vel;
            }
            controller_wait(1);
        }
    }
}

void wind_boss_approach(int count, int *vel, int target) {
    Actor *a = g_current_controller->actor;
    animation_select_stream(1, 1);
    do {
        if (a->x < g_player_controller->actor->x)
            player_set_horizontal_velocity((byte *)a, 0x40000);
        else
            player_set_horizontal_velocity((byte *)a, -0x40000);
        count--;
        actor_face_opponent(a);
        animation_advance(a);
        wind_boss_hover(vel, target, 3);
        wind_boss_answer_ice((u32)vel, target);
    } while (ABS(a->x - g_player_controller->actor->x) > 0x17C00 && count > 0);
    player_set_horizontal_velocity((byte *)a, 0);
    animation_select_stream(1, 0);
}

void wind_boss_choose_step(int count, int a, int b)
{
    Actor *actor = g_current_controller->actor;
    int i;

    for (i = 0; i < count; i++) {
        wind_boss_face_player();
        animation_advance(actor);
        wind_boss_hover(a, b, 2);
        wind_boss_answer_ice(a, b);
        if (ABS(actor->x - g_player_controller->actor->x) < 0x10400) {
            wind_boss_retreat((int *)a, b);
            return;
        }
        if (ABS(actor->x - g_player_controller->actor->x) > 0x22600) {
            wind_boss_dash(a, b);
            return;
        }
        if (ABS(actor->x - g_player_controller->actor->x) > 0x17C00) {
            wind_boss_approach(random_uniform(20) + 10, a, b);
            return;
        }
    }
}

/* Both Wind callers pass this pair. The action ignores it. */
void wind_boss_diving_kick(int *unused_velocity, int unused_target)
{
    Actor *a = g_current_controller->actor;
    int i;
    u16 r;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 13);
    animation_advance((byte *)a);
    if (a->x < g_player_controller->actor->x)
        player_set_horizontal_velocity((byte *)a, 0x70000);
    else
        player_set_horizontal_velocity((byte *)a, -0x70000);
    i = 0;
    a->velocity_y = 0x3C000;
    do {
        controller_wait(1);
        r = strike_query(strike_lists_by_kind[a->kind]->strike14, 0);
        if (r == 0x8000) break;
    } while (++i < 14);
    if (r == 0x8000 && !strike_was_blocked) {
        a->velocity_x = (int)a->velocity_x >> 1;
        a->velocity_y = (int)a->velocity_y >> 1;
        controller_wait(2);
        a->velocity_x = (int)a->velocity_x >> 1;
        a->velocity_y = (int)a->velocity_y >> 1;
        controller_wait(2);
        actor_clear_motion(a);
        controller_wait(26);
    }
    actor_clear_motion(a);
    animation_select_stream(1, 3);
    animation_play_phase(3);
    g_current_controller->airborne_ticks = 0;
    a->velocity_y = -0xC0000;
    a->acceleration_y = 0x6000;
    for (i = 0; i < 8; i++) controller_wait(1);
    actor_clear_motion(a);
    g_current_controller->airborne_ticks = 1;
    animation_select_stream(1, 0);
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void wind_boss_take_off(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    actor_clear_motion(temp_s0);
    actor_apply_normal_palette();
    temp_s0->flags |= 4;
    fighter_show_in_front();
    g_current_controller->control_flags |= 0x10;
    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    g_current_controller->action = 0x117;
    field_802F60AC = 1;
    g_current_controller->floor_y = temp_s0->y;
    sfx_play_random_sound(0x95, 3, 0, sfx_pan_from_view());
    animation_select_stream(1U, 3);
    animation_play_phase(3U);
    temp_s0->acceleration_y = 0x6000;
    temp_s0->velocity_y = 0xFFF30000 - ((temp_s0->y + 0xB9700) * 4);
    do {
        controller_wait(1);
    } while ((u32) temp_s0->y > 0xFFF39700U);
    temp_s0->y = -0xC6900;
    actor_clear_motion(temp_s0);
    g_current_controller->action = 0;
    g_current_controller->airborne_ticks = 1;
    RESUME_WITH_TARGET(wind_boss_decide);
}
