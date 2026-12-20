#include "actors.h"
typedef struct {
    int x, y;
    byte pad8[8];
    short left;
    byte pad12[6];
    short right;
    byte pad1A[0x9E];
} Room;
extern Room *field_800C2568;
extern int D_802F5E30;
extern byte field_8009F988[];
extern void actor_set_input_map(Actor *, int);

void func_802F3B14(void)
{
    int left = field_800C2568[51].x + field_800C2568[51].left;
    int right = field_800C2568[51].x + field_800C2568[51].right;
    if (field_800C2568[51].y < player_actor->y >> 8)
        D_802F5E30 = 0;
    if (player_actor->y >= field_800C2568[51].y + 100000)
        g_player_controller->field6B2 = 0;
    if (player_actor->y >= field_800C2568[51].y + 30000) {
        actor_set_input_map(g_current_controller->actor, (int)field_8009F988);
        if (actor_left_fixed(player_actor) >> 8 < left) {
            if ((int)player_actor->field14 <= 0xBB300)
                player_actor->field14 = 0xBB300;
        } else if (actor_right_fixed(player_actor) >> 8 > right) {
            if ((int)player_actor->field14 >= -0xBB300)
                player_actor->field14 = -0xBB300;
        } else
            player_actor->field14 = 0;
    }
}
