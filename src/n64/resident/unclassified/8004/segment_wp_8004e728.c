#include "actors.h"
extern void controller_wait(int ticks);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern byte *animation_select_stream(u16 bank, short index);
extern int animation_advance(byte *);
extern void action_exit(Actor *actor);
extern void reaction_preamble(int, int, int, int);
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
#define ABS(x) ((x) < 0 ? -(x) : (x))
void reaction_ice_floor_hold(void)
{
    Actor *a = g_current_controller->actor;
    short start = g_current_controller->args[6];
    short i;
    int target = g_current_controller->args[7];
    short flag;
    int d;
    monk_drop_weapon(a);
    grunt_drop_weapon(g_current_controller->actor);
    g_current_controller->args[6] = a->x + ((a->render & 0x10) ? -1 : 1);
    reaction_preamble(2, 0, 0, 0);
    g_current_controller->action = 0x624;
    g_current_controller->combo_hits--;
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
    action_exit(a);
}
