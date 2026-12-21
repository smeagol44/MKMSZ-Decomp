#include "action_calls.h"
#include "restart.h"

extern void enemy_approach(void);
extern int random_uniform(unsigned int n);
extern void func_802F37B4(void);
extern void func_802F3858(int count, int a, int b);
extern void func_802F3EEC(int count, int a, int b);
extern void func_802F4578(int unused, int floor);
extern void func_802F5290(u32, u32);
extern void func_802F5534(int *, int);
extern void func_802F4E2C(int *, int);

#define ABS(x) ((x) < 0 ? -(x) : (x))

void func_802F572C(void)
{
    short done = 0;
    Actor *actor = g_current_controller->actor;
    int velocity = -0x4000;
    int target = actor->y;

    animation_select_stream(1, 0);
    func_802F3EEC(10, (int)&velocity, target);
    do {
        if (ABS(actor->x - g_player_controller->actor->x) < 0x14000 &&
            ABS(actor->x - g_player_controller->actor->x) > 0x6400) {
            switch ((u32)random_uniform(6) - 1) {
            case 0:
            case 1:
                if (actor->y > target - 0x1200 && actor->y < target + 0x1200 &&
                    !g_player_controller->field6B2) {
                    func_802F4578((int)&velocity, target);
                    func_802F3EEC(20, (int)&velocity, target);
                }
                break;
            case 2:
            case 3:
                if (actor->y > target - 0x1200 && actor->y < target + 0x1200)
                    func_802F5534(&velocity, target);
                break;
            default:
                func_802F3EEC(random_uniform(15) + 10, (int)&velocity, target);
                break;
            }
        } else if (ABS(actor->x - g_player_controller->actor->x) < 0x1F400 &&
                   ABS(actor->x - g_player_controller->actor->x) > 0x13600) {
            switch (random_uniform(11)) {
            case 1:
                if (actor->x > 0x954800 && actor->x < 0xA13C00) {
                    done = 1;
                    func_802F37B4();
                }
                break;
            case 2:
            case 3:
                func_802F5290((u32)&velocity, target);
                func_802F3EEC(random_uniform(15) + 10, (int)&velocity, target);
                break;
            case 4:
            case 5:
                func_802F4E2C(&velocity, target);
                break;
            case 6:
                func_802F3858(random_uniform(5) + 5, (int)&velocity, target);
                /* fall through */
            default:
                func_802F3EEC(random_uniform(15) + 10, (int)&velocity, target);
                break;
            }
        } else {
            func_802F3EEC(random_uniform(15) + 10, (int)&velocity, target);
        }
    } while (!done);
    RESUME_WITH_TARGET(enemy_approach);
}
