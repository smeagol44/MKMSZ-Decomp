#include "action_calls.h"

extern u32 field_800C11D8;
extern int random_uniform(unsigned int), actor_faces_player(void);
extern void actor_start_run(void), fighter_loop_idle(void), fighter_play_two_jabs(void);
extern void fighter_turn_in_place(void), actor_apply_normal_palette(void);
extern void enemy_move_low_kick_record_1(void), player_move_high_kick(void);
extern void player_move_roundhouse(void), player_move_low_kick(void);

static __inline__ int distance(Actor *actor)
{
    return (int)((u32)actor->x - player_actor->x) >> 8;
}

static __inline__ void advance(void)
{
    animation_rate_advance();
    controller_wait(1);
}

static __inline__ void check_facing(void)
{
    if ((u16)actor_faces_player() == 0x4000)
        fighter_turn_in_place();
}

void fighter_pursue_with_random_moves(void)
{
    Actor *actor = g_current_controller->actor;
    int dx, choice_or_ticks;

    actor_clear_motion(actor);
    actor_apply_normal_palette();
    g_current_controller->action = 0;
    for (;;) {
        random_uniform(32);
        fighter_loop_idle();
        actor_clear_motion(actor);
        while (field_800C11D8 || !g_player_controller)
            advance();
        while (!g_current_controller->field6CE) {
            dx = distance(actor);
            if (dx > 128)
                break;
            advance();
        }
        dx = distance(actor);
        if (dx > 128) {
            check_facing();
            actor_start_run();
            if (distance(actor) > 96) {
                do {
                    advance();
                } while (distance(actor) > 96);
            }
            continue;
        }
        if (dx < -128) {
            check_facing();
            actor_start_run();
            if (distance(actor) < -96) {
                do {
                    advance();
                } while (distance(actor) < -96);
            }
            continue;
        }

        actor_clear_motion(actor);
        check_facing();
        choice_or_ticks = random_uniform(256);
        if (choice_or_ticks > 180)
            player_move_low_kick();
        else if (choice_or_ticks > 120)
            player_move_high_kick();
        else if (choice_or_ticks > 64)
            enemy_move_low_kick_record_1();
        else
            player_move_roundhouse();
        choice_or_ticks = random_uniform(256);
        fighter_loop_idle();
        while (choice_or_ticks--)
            advance();
    }
}

void fighter_pursue_with_jabs(void)
{
    Actor *actor = g_current_controller->actor;
    int dx, ticks;

    actor_clear_motion(actor);
    actor_apply_normal_palette();
    g_current_controller->action = 0;
    for (;;) {
        random_uniform(32);
        fighter_loop_idle();
        actor_clear_motion(actor);
        while (field_800C11D8 || !g_player_controller)
            advance();
        while (!g_current_controller->field6CE) {
            dx = distance(actor);
            if (dx > 128)
                break;
            advance();
        }
        dx = distance(actor);
        if (dx > 128) {
            actor_start_run();
            if (distance(actor) > 96) {
                do {
                    advance();
                } while (distance(actor) > 96);
            }
            continue;
        }
        if (dx < -128) {
            actor_start_run();
            if (distance(actor) < -96) {
                do {
                    advance();
                } while (distance(actor) < -96);
            }
            continue;
        }

        actor_clear_motion(actor);
        fighter_play_two_jabs();
        ticks = random_uniform(256);
        fighter_loop_idle();
        while (ticks--)
            advance();
    }
}
