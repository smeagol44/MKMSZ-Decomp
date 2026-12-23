#include "experience.h"
#include "target_access.h"
Controller *controller_clone_alloc(int type, Process entry);
void controller_remove_masked(u16 type, u16 mask);
extern void D_80062908(void);
extern int stage_id;
extern int player_experience;
extern short field_800A63FC[];
extern u16 pickup_state;
extern u16 special_lock;

void combo_finish(void)
{
    Controller *c;
    Controller *child;
    Actor *actor;
    u16 action;
    int t;

    c = g_current_controller;
    if (c->health != 0) {
        if (c == g_player_controller) {
            pickup_state = 0;
        }
        if (c->combo_hits >= 2 && c != g_player_controller) {
            controller_remove_masked(0x4E, 0xFFFF);
            award_scaled_experience(g_current_controller, g_current_controller->combo_hits * 2);
            if (player_experience < field_800A63FC[stage_id]) {
                child = controller_clone_alloc(0x4E, D_80062908);
                /* The XP popup can take the last free slot. Stock still
                 * publishes the combo hits, then the local XP tally. */
                TARGET_AT(u32, child, 0x718) = g_current_controller->combo_hits;
                TARGET_AT(u32, child, 0x714) = g_current_controller->xp_tally;
            }
        }
        g_current_controller->combo_hits = 0;
        g_current_controller->xp_tally = 0;
        g_current_controller->hit_streak = 0;
        g_current_controller->field6C8 = 0;
        action = g_current_controller->action;
        t = action != 0x700;
        if (t && ((action != 0x701) & (action != 0x30F))) {
            g_current_controller->action = 0;
        }
        g_current_controller->strike_index = 0;
        g_current_controller->actor->flags &= ~0xD0C;
        special_lock = 0;
        actor = g_current_controller->actor;
        if (!(actor->flags & 0x20)) {
            actor->flags |= 0x10;
        }
        g_current_controller->actor->render &= ~0x20;
        g_current_controller->control_flags &= ~0x1E;
    }
}
