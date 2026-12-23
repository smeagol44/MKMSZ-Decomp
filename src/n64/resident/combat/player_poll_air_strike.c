#include "actors.h"

extern void controller_wait(int ticks);
extern void actor_clear_motion(Actor *a);
extern u16 strike_query(int a, u16 b);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_rate_init(u16 period);
extern void animation_rate_advance(void);
extern void fighter_fall_to_floor(Actor *actor);
extern int *strike_lists_by_kind[];

u16 player_poll_air_strike(u16 idx, u16 count, u16 rate, u32 step, short anim)
{
    Actor *a = g_current_controller->actor;
    a->acceleration_y = step;
    g_current_controller->field684 = (Controller *)g_current_controller->args[2];
    if (rate & 1)
        rate--;
    animation_rate_init(rate);
    animation_select_stream(0, anim);
    if (a->y < g_current_controller->floor_y) {
    loop:
            controller_wait(1);
            animation_rate_advance();
            if (*(u32 *)g_current_controller->stream == 0) {
                if (a->y >= g_current_controller->floor_y)
                    goto done;
                if (strike_query(strike_lists_by_kind[a->kind][idx], 0) == 0x8000)
                    return 0x8000;
            }
            if (--count == 0) {
                g_current_controller->field68C = 0;
                g_current_controller->stream += 4;
                fighter_fall_to_floor(a);
                return 0x4000;
            }
        if ((int)a->velocity_y < 0 || a->y < g_current_controller->floor_y)
            goto loop;
    }
done:
    g_current_controller->airborne_ticks = 0;
    actor_clear_motion(a);
    a->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : a->y;
    return 0x4000;
}
