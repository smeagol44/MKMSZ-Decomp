#include "action_calls.h"
#include "restart.h"

extern Controller *field_801AE548;
extern int stage_id;
extern void overlay_target_802F2DA8(void);
extern void run_kind12_defeat(void), func_8003E5F8(void), func_80044874(void);
extern void func_80053DA8(void), func_80053E8C(void), fighter_get_up(int);

/* Resident code supplies an overlay address for selector 8. This is
 * a numeric target, without assuming which package is resident. */
void func_80056D50(void)
{
    u32 raw;
    int kind;
    if (g_current_controller == field_801AE548) field_801AE548 = 0;
    if (g_current_controller->actor->field78 == 12) {
        RESUME_WITH_TARGET(run_kind12_defeat);
    }
    if (g_current_controller->actor->field78 == 11) {
        RESUME_WITH_TARGET(func_8003E5F8);
    }
    if (g_current_controller->actor->field78 == 8) {
        RESUME_WITH_TARGET(overlay_target_802F2DA8);
    }
    if (g_current_controller->actor->field78 == 27) {
        RESUME_WITH_TARGET(func_80044874);
    }
    raw = g_current_controller->actor->field78;
    kind = (u16)raw;
    if (((kind != 18) & (kind != 8)) && ((kind != 14) & (kind != 10)) &&
        ((kind != 9) & (kind != 13)) && ((kind != 28) & (kind != 19)) &&
        raw - 20 >= 2 && raw - 22 >= 2 && ((kind != 24) & (kind != 17)) &&
        ((stage_id != 7) & (stage_id != 9))) {
        func_80053DA8();
    } else {
        func_80053E8C();
    }
    controller_wait(900);
    g_current_controller->action = 0x503;
    g_current_controller->field654 = 41;
    fighter_get_up(33);
}
