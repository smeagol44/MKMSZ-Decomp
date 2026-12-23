#include "action_calls.h"

extern void sfx_play_player_1b_or_1c(void), fighter_land_vertical_jump(void), fighter_fall_to_floor(Actor *);
extern Controller *player_find_nearest_opponent(void);
extern int fighter_hang_or_land(Actor *, int);
extern u16 player_poll_air_strike(u16, u16, u16, u32, short);
extern void sfx_play_random_kind_sound(int, unsigned int, int, int, int);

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
