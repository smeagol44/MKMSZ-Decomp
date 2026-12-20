#include "actors.h"
extern void controller_wait(int ticks);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern byte *animation_select_stream(u16 bank, short index);
extern int animation_advance(byte *);
extern void func_800328FC(Actor *actor);
extern void func_80053028(int, int, int, int);
extern void func_800572C4(Actor *);
extern void func_80057478(Actor *);
#define ABS(x) ((x) < 0 ? -(x) : (x))
void func_8004E728(void)
{
    Actor *a = g_current_controller->actor;
    short start = g_current_controller->args[6];
    short i;
    int target = g_current_controller->args[7];
    short flag;
    int d;
    func_800572C4(a);
    func_80057478(g_current_controller->actor);
    g_current_controller->args[6] = a->x + ((a->render & 0x10) ? -1 : 1);
    func_80053028(2, 0, 0, 0);
    g_current_controller->action = 0x624;
    g_current_controller->field6CC--;
    if (target < a->x) {
        player_set_horizontal_velocity((byte *)a, 0x7333);
        flag = 0;
    } else {
        player_set_horizontal_velocity((byte *)a, -0x7333);
        flag = 0;
    }
    animation_select_stream(0, 0x20);
    for (i = start; i < 0xBC; i++) {
        d = a->x - target;
        if (ABS(d) > 0x4800) {
            if (d < 0) {
                player_set_horizontal_velocity((byte *)a, 0x7333);
            } else {
                player_set_horizontal_velocity((byte *)a, -0x7333);
            }
        }
        flag ^= 1;
        if (flag && (animation_advance((byte *)a) & 3) == 2) {
            animation_select_stream(0, 0x20);
            animation_advance((byte *)a);
        }
        controller_wait(2);
    }
    func_800328FC(a);
}
