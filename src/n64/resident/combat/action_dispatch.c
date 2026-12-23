#include "action_calls.h"
#include "restart.h"

extern Controller *boss_controller;
extern int stage_id;
extern void overlay_target_802F2DA8(void);
extern void fire_god_run_defeat(void), water_god_defeat_sequence(void), quan_chi_defeat_standing(void);
extern void fighter_dissolve_after_defeat(void), fighter_dissolve_by_kind(void), fighter_get_up(int);

/* Resident code supplies an overlay address for selector 8. This is
 * a numeric target, without assuming which package is resident. */
void fighter_run_defeat(void)
{
    u32 raw;
    int kind;
    if (g_current_controller == boss_controller) boss_controller = 0;
    if (g_current_controller->actor->kind == 12) {
        RESUME_WITH_TARGET(fire_god_run_defeat);
    }
    if (g_current_controller->actor->kind == 11) {
        RESUME_WITH_TARGET(water_god_defeat_sequence);
    }
    if (g_current_controller->actor->kind == 8) {
        RESUME_WITH_TARGET(overlay_target_802F2DA8);
    }
    if (g_current_controller->actor->kind == 27) {
        RESUME_WITH_TARGET(quan_chi_defeat_standing);
    }
    raw = g_current_controller->actor->kind;
    kind = (u16)raw;
    if (((kind != 18) & (kind != 8)) && ((kind != 14) & (kind != 10)) &&
        ((kind != 9) & (kind != 13)) && ((kind != 28) & (kind != 19)) &&
        raw - 20 >= 2 && raw - 22 >= 2 && ((kind != 24) & (kind != 17)) &&
        ((stage_id != 7) & (stage_id != 9))) {
        fighter_dissolve_after_defeat();
    } else {
        fighter_dissolve_by_kind();
    }
    controller_wait(900);
    g_current_controller->action = 0x503;
    g_current_controller->health = 41;
    fighter_get_up(33);
}
