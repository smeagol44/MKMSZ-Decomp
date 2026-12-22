#include "action_calls.h"
#include "wind_facing.h"

extern void func_802F3698(int *vel, int target, int count);
extern void func_802F3B20(u32 a, u32 b);
extern void func_802F5534(int *, int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern u16 field_802F6638[];

#define MAGNITUDE(x) ((x) >= 0 ? (x) : -(x))

void func_802F3CBC(int *velocity, int target)
{
    Actor *actor = g_current_controller->actor;
    int speed, raw;

    animation_select_stream(1, 2);
    do {
        raw = g_player_controller->actor->field14;
        /* Both expressions use the original velocity. GCC shares the
         * absolute value while keeping the copy in the branch delay slot. */
        speed = MAGNITUDE(raw);
        if (MAGNITUDE(raw) < 0x30000)
            speed = 0x30000;
        if (actor->x < g_player_controller->actor->x)
            player_set_horizontal_velocity((byte *)actor, -speed);
        else
            player_set_horizontal_velocity((byte *)actor, speed);
        actor_face_opponent(actor);
        animation_advance((byte *)actor);
        func_802F3698(velocity, target, 3);
        func_802F3B20((u32)velocity, target);
        if (MAGNITUDE(actor->x - g_player_controller->actor->x) < 0x14000 &&
            MAGNITUDE(actor->x - g_player_controller->actor->x) > 0x6400 &&
            actor->y > target - 0x1200 && actor->y < target + 0x1200 &&
            random_permille(field_802F6638[difficulty]) != 0x4000) {
            func_802F5534(velocity, target);
            return;
        }
    } while (MAGNITUDE(actor->x - g_player_controller->actor->x) < 0x12C00);
    func_802F360C(actor);
    player_set_horizontal_velocity((byte *)actor, 0);
    animation_select_stream(1, 0);
}
