#include "action_calls.h"
#include "restart.h"

extern void func_80053028(int, int, int, int), func_800579D4(void), func_80064C18(int, int, int);
extern void func_800604CC(void);
extern void player_set_horizontal_velocity(byte *, u32);
extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern int field_802C0FF0;
extern void func_80030E98(u16, short), func_8003B150(void), func_8004F6A0(void);

void func_8004F7F8(void)
{
    /* The contact routine passes its current frame via controller +0x718. */
    short frame = g_current_controller->args[7];
    Actor *actor = g_current_controller->actor;

    func_80053028(2, 0, 0, 0);
    func_80064C18(0x131, 0, func_80064FA4());
    func_800579D4();
    if (frame < 13) {
        if (actor->render & 0x10)
            player_set_horizontal_velocity((byte *)actor, 0x39999);
        else
            player_set_horizontal_velocity((byte *)actor, -0x39999);
        g_current_controller->arg0 = 4;
        g_current_controller->records = 0;
    } else {
        player_set_horizontal_velocity((byte *)actor, 0);
        g_current_controller->arg0 = 1;
        if (!g_current_controller->field654)
            g_current_controller->records = (struct Pickup *)8;
        else
            g_current_controller->records = (struct Pickup *)2;
    }
    controller_clone_alloc(0x15, func_8004F6A0);
    func_80030E98(6, 32);
    if (!g_current_controller->field654) {
        player_actor->layer = field_802C0FF0 + 1;
        g_current_controller->args[3] = 18;
        g_current_controller->args[2] = player_actor->z;
        g_current_controller->arg0 = actor_left_fixed(player_actor);
        g_current_controller->records = (struct Pickup *)actor_right_fixed(player_actor);
        g_current_controller->args[0] = actor_top_fixed(player_actor);
        g_current_controller->args[1] = actor_bottom_fixed(player_actor);
        controller_clone_alloc(0x15, func_800604CC);
        RESUME_WITH_TARGET(func_8003B150);
    }
    if (frame >= 13) {
        if (actor->render & 0x10)
            player_set_horizontal_velocity((byte *)actor, 0x39999);
        else
            player_set_horizontal_velocity((byte *)actor, -0x39999);
        func_80030E98(6, 32);
    }
    func_800328FC(actor);
}
