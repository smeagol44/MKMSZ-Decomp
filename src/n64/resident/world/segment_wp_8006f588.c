#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int field_802C1AB8;
extern int func_800343E8(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void func_80067CD0(int, int), func_8006DC18(void), func_8006DCD4(void), func_8006F1CC(void);
extern void func_8006F528(void);
void func_8006F588(void)
{
    func_8006DC18();
    if ((u16)func_800343E8() == 0x4000) {
        g_current_controller->action = 0x300;
        func_80067CD0(field_802C1AB8, 3);
        gameplay_sfx_wrapper(0x209, 0, sfx_pan_at_fixed_x(field_802C1900->x));
        field_802ECD70->frame = 0;
        if (!encounter_play_turn()) func_8006F528();
        RESUME_WITH_TARGET(func_8006F588);
    }
    while (field_800C11DC->args[0] || g_player_controller->action == 0x502) {
        encounter_pose_step_forward();
        field_800C11DC->args[0]--;
        controller_wait(4);
    }
    func_8006DCD4();
    func_8006F1CC();
    RESUME_WITH_TARGET(func_8006F588);
}
