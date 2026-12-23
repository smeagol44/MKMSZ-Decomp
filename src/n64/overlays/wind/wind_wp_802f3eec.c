#include "actors.h"
#include "wind_facing.h"
extern int animation_advance(Actor *);
extern void wind_boss_hover(int, int, int);
extern void wind_boss_answer_ice(int, int);
extern void wind_boss_retreat(int *, int);
extern void wind_boss_dash(int, int);
extern void wind_boss_approach(int count, int vel, int target);
extern int random_uniform(unsigned int n);
#define ABS(x) ((x) < 0 ? -(x) : (x))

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
