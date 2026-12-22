#include "actors.h"
#include "restart.h"

extern int enemy_stop_motion(void);
extern void func_80008590(void);
extern void enemy_end_action(void);
extern void func_8000B898(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern void actor_face_opponent(Actor *actor);
extern void enemy_poll_reactions(void);
extern int enemy_floor_ahead(int, int);
extern int func_800343E8(void);
extern void enemy_turn_then_end(void);
extern short field_802E7DE8;
extern void actor_start_run(void);

int enemy_advance_until_near(u16 *count, short limit)
{
    int a, b, d;
    g_current_controller->saved_entry = (Process)enemy_advance_until_near;
    actor_face_opponent(g_current_controller->actor);
    if (enemy_floor_ahead(-(int)g_current_controller->field6A0, 0x60)) {
        func_80008590();
        do {
            if ((u16)func_800343E8() == 0x4000) {
                RESUME(enemy_turn_then_end);
                controller_wait(1);
            } else
                controller_wait(1);
            func_8000B898();
            animation_rate_advance();
            enemy_poll_reactions();
            if (field_802E7DE8) {
                controller_wait(1);
                enemy_end_action();
            }
            if (!enemy_floor_ahead(-(int)g_current_controller->field6A0, 0x60)) break;
            a = g_current_controller->actor->x >> 8;
            b = g_player_controller->actor->x >> 8;
            d = a - b;
            if (d < 0) d = b - a;
            if (d < limit) break;
        } while (--*count);
    }
    return enemy_stop_motion() & 0xFFFF;
}

int enemy_run_until_near(u16 count, short limit)
{
    int a, b, d;
    g_current_controller->saved_entry = (Process)enemy_run_until_near;
    if (enemy_floor_ahead(-(int)g_current_controller->field6A0, 0x60)) {
        actor_start_run();
        do {
            if ((u16)func_800343E8() == 0x4000) RESUME(enemy_turn_then_end);
            controller_wait(1);
            func_8000B898();
            animation_rate_advance();
            enemy_poll_reactions();
            if (field_802E7DE8) {
                controller_wait(1);
                enemy_end_action();
            }
            if (!enemy_floor_ahead(-(int)g_current_controller->field6A0, 0x60)) break;
            a = g_current_controller->actor->x >> 8;
            b = g_player_controller->actor->x >> 8;
            d = a - b;
            if (d < 0) d = b - a;
            if (d < limit) break;
        } while (--count);
    }
    return enemy_stop_motion() & 0xFFFF;
}
