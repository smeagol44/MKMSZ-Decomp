#include "actors.h"
extern byte *animation_select_stream(u16 bank, short index);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void actor_face_opponent(Actor *actor);
extern int animation_advance(Actor *actor);
extern void wind_boss_hover(int *vel, int target, int count);
extern void wind_boss_answer_ice(u32 a, u32 b);
#define ABS(x) ((x) < 0 ? -(x) : (x))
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
