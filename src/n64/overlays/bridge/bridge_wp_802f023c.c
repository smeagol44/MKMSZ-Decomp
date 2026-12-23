#include "actors.h"
#include "encounter_pose.h"
extern int bridge_802F2214;
extern int func_800343E8(void);
extern void func_80067CD0(int, int), func_80067BF4(void), func_80028794(int);

void bridge_boss_stand(void)
{
    Controller *c;
    if (g_current_controller->action == 0x305 && (u16)func_800343E8() == 0x8000) {
        func_80067CD0(bridge_802F2214, 1);
        field_801AE460->frame = 6;
        func_80067BF4();
    }
    c = g_current_controller;
    if (c->action != 0x303) {
        field_801AE460->frame = 0;
        c->action = 0x303;
        func_80067CD0(bridge_802F2214, 0);
        return;
    }
    encounter_pose_step_forward();
    func_80028794(2);
}
