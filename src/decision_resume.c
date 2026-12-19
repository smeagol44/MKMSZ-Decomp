#include "action_calls.h"
#include "restart.h"
#include "moving_record.h"
extern void func_80003E68(void);
extern void func_80004D44(void);
extern void func_800061E0(void);
extern void func_800062E8(void);
extern void func_80007C48(void);
extern void func_80008408(void);
extern int func_80008740(void);
extern void func_80008B48(void);
extern void func_8000B85C(int);
extern void func_8000B898(void);
extern void func_8000BB00(void);
extern void func_8002FF50(void);
extern int func_800343E8(void);
extern int func_80034A20(void);
extern void func_80048604(void);
extern void func_80048D90(void);
extern void func_80054038(void);

void func_80003B54(void)
{
    if (g_current_controller->actor->field78 == 0x1D) {
        if (g_current_controller->actor->tag == 0x40) {
            RESUME_WITH_TARGET(func_80048604);
        } else {
            RESUME_WITH_TARGET(func_80048D90);
        }
    }
    g_current_controller->saved_entry = func_80003B54;
    if (g_current_controller->field69C != 0) {
        g_current_controller->field69C &= 0x7FFF;
        field_80111FF0[g_current_controller->field69C].f14 &= ~0x4000;
        g_current_controller->field69C = 0;
    }
    func_80008408();
    func_8000BB00();
    func_8000B898();
    func_80054038();
    func_80008B48();
    func_8002FF50();
    if (!(g_player_controller->field6BC & 0x1000) && ((func_800343E8() & 0xFFFF) == 0x4000)) {
        RESUME_WITH_TARGET(func_80007C48);
    }
    func_8000B85C(0x10);
    if ((func_80034A20() & 0xFFFF) == 0x8000) {
        func_800062E8();
    }
    func_800061E0();
    if ((func_80008740() & 0xFFFF) == 0x8000) {
        RESUME_WITH_TARGET(func_80004D44);
        return;
    }
    if (g_player_controller->action == 0x502) {
        func_80005D74();
        return;
    }
    func_80003E68();
}
