#include "actors.h"
#include "wind_facing.h"
extern int animation_advance(Actor *);
extern void func_802F3698(int, int, int);
extern void func_802F3B20(int, int);
extern void func_802F3CBC(int *, int);
extern void func_802F38E8(int, int);
extern void func_802F3B94(int count, int vel, int target);
extern int random_uniform(unsigned int n);
#define ABS(x) ((x) < 0 ? -(x) : (x))

void func_802F3EEC(int count, int a, int b)
{
    Actor *actor = g_current_controller->actor;
    int i;

    for (i = 0; i < count; i++) {
        func_802F360C();
        animation_advance(actor);
        func_802F3698(a, b, 2);
        func_802F3B20(a, b);
        if (ABS(actor->x - g_player_controller->actor->x) < 0x10400) {
            func_802F3CBC((int *)a, b);
            return;
        }
        if (ABS(actor->x - g_player_controller->actor->x) > 0x22600) {
            func_802F38E8(a, b);
            return;
        }
        if (ABS(actor->x - g_player_controller->actor->x) > 0x17C00) {
            func_802F3B94(random_uniform(20) + 10, a, b);
            return;
        }
    }
}
