#include "action_calls.h"
typedef struct {
    int x, y;
    byte pad8[0xB0];
} Room;
extern Room *field_800C2568;
extern int field_8009A8E4;
extern int field_80111E10[];
extern int field_80111E14[];
extern int field_80111E18[];
extern int field_80111E20[];
extern int field_80111E44[];
extern int field_80111E48[];
extern int D_80111E1C[];
extern int D_802F5E30;
extern int D_802F5E34;
extern void func_800320A4(void);
extern void func_802F2038(void);
extern byte D_802F5BBC[];

void func_802F42A0(void)
{
    int d;
    while (player_actor->y < D_802F5E34 + 100000) {
        d = ((int)player_actor->field14 >> 7) + ((int)player_actor->field14 >> 8);
        if ((d > 0 && player_actor->x + d > D_802F5E30) || (d < 0 && player_actor->x + d < D_802F5E30)) {
            player_actor->x = D_802F5E30;
            player_actor->field14 = 0;
        }
        animation_rate_advance();
        controller_wait(1);
    }
    field_80111E18[0] = 1;
    field_80111E44[0] = player_actor->field38 = player_actor->x = field_80111E10[0] = field_80111E14[0] = -0x1F8000;
    field_80111E48[0] = D_80111E1C[0] = field_80111E20[0] = (field_800C2568[20].y << 8) - field_8009A8E4;
    player_actor->y = player_actor->field3C = -100000;
    g_current_controller->args[4] = 0;
    func_800321D0(player_actor, 0xD, 0xD, 0xD, 1, -1);
    func_800320A4();
    g_current_controller->args[6] = (u32)D_802F5BBC;
    controller_clone_alloc(0x15, func_802F2038);
    func_800328FC(player_actor);
}
