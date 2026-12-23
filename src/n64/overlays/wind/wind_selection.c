#include "action_calls.h"
#include "restart.h"

extern void enemy_approach(void);
extern int random_uniform(unsigned int n);
extern void wind_boss_descend(void);
extern void wind_boss_idle_hover(int count, int a, int b);
extern void wind_boss_choose_step(int count, int a, int b);
extern void wind_boss_grab_and_throw(int unused, int floor);
extern void wind_boss_push_answer(u32, u32);
extern void wind_boss_diving_kick(int *, int);
extern void wind_boss_suction_attack(int *, int);

#define ABS(x) ((x) < 0 ? -(x) : (x))

void wind_boss_decide(void)
{
    short done = 0;
    Actor *actor = g_current_controller->actor;
    int velocity = -0x4000;
    int target = actor->y;

    animation_select_stream(1, 0);
    wind_boss_choose_step(10, (int)&velocity, target);
    do {
        if (ABS(actor->x - g_player_controller->actor->x) < 0x14000 &&
            ABS(actor->x - g_player_controller->actor->x) > 0x6400) {
            switch ((u32)random_uniform(6) - 1) {
            case 0:
            case 1:
                if (actor->y > target - 0x1200 && actor->y < target + 0x1200 &&
                    !g_player_controller->airborne_ticks) {
                    wind_boss_grab_and_throw((int)&velocity, target);
                    wind_boss_choose_step(20, (int)&velocity, target);
                }
                break;
            case 2:
            case 3:
                if (actor->y > target - 0x1200 && actor->y < target + 0x1200)
                    wind_boss_diving_kick(&velocity, target);
                break;
            default:
                wind_boss_choose_step(random_uniform(15) + 10, (int)&velocity, target);
                break;
            }
        } else if (ABS(actor->x - g_player_controller->actor->x) < 0x1F400 &&
                   ABS(actor->x - g_player_controller->actor->x) > 0x13600) {
            switch (random_uniform(11)) {
            case 1:
                if (actor->x > 0x954800 && actor->x < 0xA13C00) {
                    done = 1;
                    wind_boss_descend();
                }
                break;
            case 2:
            case 3:
                wind_boss_push_answer((u32)&velocity, target);
                wind_boss_choose_step(random_uniform(15) + 10, (int)&velocity, target);
                break;
            case 4:
            case 5:
                wind_boss_suction_attack(&velocity, target);
                break;
            case 6:
                wind_boss_idle_hover(random_uniform(5) + 5, (int)&velocity, target);
                /* fall through */
            default:
                wind_boss_choose_step(random_uniform(15) + 10, (int)&velocity, target);
                break;
            }
        } else {
            wind_boss_choose_step(random_uniform(15) + 10, (int)&velocity, target);
        }
    } while (!done);
    RESUME_WITH_TARGET(enemy_approach);
}
