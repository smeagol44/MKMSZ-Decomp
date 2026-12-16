#include "action_calls.h"
typedef struct {
    int x, y, field8, width, height, active, flags;
    byte pad1C[0x20];
} Trigger;
extern Trigger *scene_trigger;
void func_800360F0(void)
{
    int i = g_current_controller->args[6];
    int width = scene_trigger[i].width;
    int left = (scene_trigger[i].x - (width >> 1)) << 8;
    int right = left + (width << 8);
    int d;
    while (player_actor->step) {
        d = left - actor_left_fixed(player_actor);
        if (d > 0) player_actor->x += d;
        d = right - actor_right_fixed(player_actor);
        if (d < 0) player_actor->x += d;
        controller_wait(2);
    }
    func_80028564();
}
