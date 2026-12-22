#include "action_calls.h"

extern u32 field_800C11D8;
extern int random_uniform(unsigned int), func_800343E8(void);
extern void actor_start_run(void), fighter_loop_idle(void), func_8002FB08(void);
extern void func_80031C10(void), func_80034658(void);
extern void func_80032E9C(void), player_move_high_kick(void);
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
    if ((u16)func_800343E8() == 0x4000)
        func_80031C10();
}

void func_8002F5CC(void)
{
    Actor *actor = g_current_controller->actor;
    int dx, choice_or_ticks;

    actor_clear_motion(actor);
    func_80034658();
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
            func_80032E9C();
        else
            player_move_roundhouse();
        choice_or_ticks = random_uniform(256);
        fighter_loop_idle();
        while (choice_or_ticks--)
            advance();
    }
}

void func_8002F8C4(void)
{
    Actor *actor = g_current_controller->actor;
    int dx, ticks;

    actor_clear_motion(actor);
    func_80034658();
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
        func_8002FB08();
        ticks = random_uniform(256);
        fighter_loop_idle();
        while (ticks--)
            advance();
    }
}
